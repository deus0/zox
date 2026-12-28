// tst: flecs_tag_reads, a value changed on one worker is read whole by another, as its tag says when (Refresh, then Update the frame after)
//  - as many writers as entities, each changes its own one's block of numbers in place, all to the frame's, and reads the one of the writer at
//    the other end, another worker's
//  - every fourth frame they change. Read with Update, the numbers are always all the same
//  - read without asking, as they're written, some are half one frame's and half another's: logged, that's what the tag is for
#define zox_tst_tag_reads_count 4096
#define zox_tst_tag_reads_frames 200
#define zox_tst_tag_reads_every 4
#define zox_tst_tag_reads_numbers 64
typedef struct { int n[zox_tst_tag_reads_numbers]; } TstNumbers;
zoxc_custom(TstNumbers);
zoxc_entity2(TstNumbersOf);     // the one it changes, the one it reads
static entity zox_tst_tag_reads_all[zox_tst_tag_reads_count], zox_tst_tag_reads_writers[zox_tst_tag_reads_count];
static int zox_tst_tag_reads_now, zox_tst_tag_reads_read, zox_tst_tag_reads_torn,
    zox_tst_tag_reads_early, zox_tst_tag_reads_early_torn;

void tst_tag_reads_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TstNumbersOf);
    const byte writes = zox_tst_tag_reads_now % zox_tst_tag_reads_every == 0;
    int read = 0, torn = 0, early = 0, early_torn = 0;
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(TstNumbersOf, of);
        if (writes) {
            TstNumbers* own = zox_getm(of->value.x, TstNumbers);
            for (int j = 0; j < zox_tst_tag_reads_numbers; j++) {
                own->n[j] = zox_tst_tag_reads_now;
            }
            zox_add(of->value.x, Refresh);
        }
        const TstNumbers* other = zox_get(of->value.y, TstNumbers);
        byte half = 0;
        for (int j = 1; j < zox_tst_tag_reads_numbers; j++) {
            half |= other->n[j] != other->n[0];
        }
        if (zox_has(of->value.y, Update)) {
            read++;
            torn += half;
        } else if (writes) {
            early++;
            early_torn += half;
        }
    }
    __atomic_add_fetch(&zox_tst_tag_reads_read, read, __ATOMIC_RELAXED);
    __atomic_add_fetch(&zox_tst_tag_reads_torn, torn, __ATOMIC_RELAXED);
    __atomic_add_fetch(&zox_tst_tag_reads_early, early, __ATOMIC_RELAXED);
    __atomic_add_fetch(&zox_tst_tag_reads_early_torn, early_torn, __ATOMIC_RELAXED);
    zox_sys_on_end();
} zoxd_system(tst_tag_reads_system);

static byte zox_tst_tag_reads_ready(ecs* world) {
    if (!zox_tst_tag_reads_now) {
        for (int i = 0; i < zox_tst_tag_reads_count; i++) {
            zox_tst_tag_reads_all[i] = zox_new();
            zox_set(zox_tst_tag_reads_all[i], TstNumbers, { { 0 } });
        }
        for (int i = 0; i < zox_tst_tag_reads_count; i++) {
            zox_tst_tag_reads_writers[i] = zox_new();
            zox_setv(zox_tst_tag_reads_writers[i], TstNumbersOf,
                ((entity2) { zox_tst_tag_reads_all[i], zox_tst_tag_reads_all[zox_tst_tag_reads_count - 1 - i] }));
        }
    }
    zox_tst_progress(zox_tst_tag_reads_now);
    return ++zox_tst_tag_reads_now > zox_tst_tag_reads_frames;
}

static void zox_tst_tag_reads_check(ecs* world) {
    zox_log("[tst] [metric] flecs_tag_reads: [%i] read by their tag, [%i] half written; [%i] as they were written, [%i] half",
        zox_tst_tag_reads_read,
        zox_tst_tag_reads_torn, zox_tst_tag_reads_early, zox_tst_tag_reads_early_torn);
    zox_tst_check(zox_tst_tag_reads_read >= zox_tst_tag_reads_count * (zox_tst_tag_reads_frames / zox_tst_tag_reads_every - 2),
        "only [%i] were read by their tag", zox_tst_tag_reads_read);
    zox_tst_check(!zox_tst_tag_reads_torn, "[%i] of [%i] read by their tag were half written",
        zox_tst_tag_reads_torn, zox_tst_tag_reads_read);
    for (int i = 0; i < zox_tst_tag_reads_count; i++) {
        zox_delete(zox_tst_tag_reads_writers[i]);
        zox_delete(zox_tst_tag_reads_all[i]);
    }
}

static void zox_tsts_tag_reads(ecs* world) {
    zoxd(TstNumbers);
    zoxd_entity2(TstNumbersOf);
    zox_system(tst_tag_reads_system, zoxp_update, [in] TstNumbersOf);
    zox_tst_add("flecs_tag_reads", zox_tst_tag_reads_ready, zox_tst_tag_reads_check, 10);
    zox_tst_set_setup("flecs_tag_reads", NULL, 1);
    zox_tst_set_manual("flecs_tag_reads");
}
