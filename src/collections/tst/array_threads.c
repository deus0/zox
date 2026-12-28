// tst: array_threads, an array resized and filled on one worker is read whole by another, by its tag (Update, the frame after)
//  - as many writers as arrays, each fills its own with the frame's number, long and short in turn so its memory moves, and reads the one of the
//    writer at the other end, another worker's
//  - read as it's written some are half one and half the other: logged (any value's the same, tst flecs_tag_reads)
#define zox_tst_array_threads_count 512
#define zox_tst_array_threads_frames 200
#define zox_tst_array_threads_every 4
zoxc_arrayd(TstBytes, byte)
zoxc_entity2(TstBytesOf);   // the one it fills, the one it reads
static entity zox_tst_array_threads_all[zox_tst_array_threads_count], zox_tst_array_threads_writers[zox_tst_array_threads_count];
static int zox_tst_array_threads_now, zox_tst_array_threads_read, zox_tst_array_threads_torn,
    zox_tst_array_threads_early, zox_tst_array_threads_early_torn;

void tst_array_threads_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TstBytesOf);
    const byte writes = zox_tst_array_threads_now % zox_tst_array_threads_every == 0;
    const int turn = zox_tst_array_threads_now / zox_tst_array_threads_every;
    int read = 0, torn = 0, early = 0, early_torn = 0;
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(TstBytesOf, of);
        if (writes) {
            TstBytes* own = zox_getm(of->value.x, TstBytes);
            resize_TstBytes(own, turn % 2 ? 400 : 100);
            memset(own->value, turn, own->length);
            zox_add(of->value.x, Refresh);
        }
        const TstBytes* other = zox_get(of->value.y, TstBytes);
        const int length = other->length;
        const byte* bytes = other->value;
        byte half = length && !bytes;
        for (int j = 0; bytes && j < length; j++) {
            half |= bytes[j] != bytes[0] || length != (bytes[0] % 2 ? 400 : 100);
        }
        if (zox_has(of->value.y, Update)) {
            read++;
            torn += half;
        } else if (writes) {
            early++;
            early_torn += half;
        }
    }
    __atomic_add_fetch(&zox_tst_array_threads_read, read, __ATOMIC_RELAXED);
    __atomic_add_fetch(&zox_tst_array_threads_torn, torn, __ATOMIC_RELAXED);
    __atomic_add_fetch(&zox_tst_array_threads_early, early, __ATOMIC_RELAXED);
    __atomic_add_fetch(&zox_tst_array_threads_early_torn, early_torn, __ATOMIC_RELAXED);
    zox_sys_on_end();
} zoxd_system(tst_array_threads_system);

static byte zox_tst_array_threads_ready(ecs* world) {
    if (!zox_tst_array_threads_now) {
        for (int i = 0; i < zox_tst_array_threads_count; i++) {
            zox_tst_array_threads_all[i] = zox_new();
            zox_set(zox_tst_array_threads_all[i], TstBytes, { 0 });
        }
        for (int i = 0; i < zox_tst_array_threads_count; i++) {
            zox_tst_array_threads_writers[i] = zox_new();
            zox_setv(zox_tst_array_threads_writers[i], TstBytesOf,
                ((entity2) { zox_tst_array_threads_all[i], zox_tst_array_threads_all[zox_tst_array_threads_count - 1 - i] }));
        }
    }
    zox_tst_progress(zox_tst_array_threads_now);
    return ++zox_tst_array_threads_now > zox_tst_array_threads_frames;
}

static void zox_tst_array_threads_check(ecs* world) {
    zox_log("[tst] [metric] array_threads: [%i] read by their tag, [%i] half written; [%i] as they were written, [%i] half",
        zox_tst_array_threads_read,
        zox_tst_array_threads_torn, zox_tst_array_threads_early, zox_tst_array_threads_early_torn);
    zox_tst_check(zox_tst_array_threads_read >= zox_tst_array_threads_count * (zox_tst_array_threads_frames / zox_tst_array_threads_every - 2),
        "only [%i] were read by their tag", zox_tst_array_threads_read);
    zox_tst_check(!zox_tst_array_threads_torn, "[%i] of [%i] read by their tag were half written",
        zox_tst_array_threads_torn, zox_tst_array_threads_read);
    for (int i = 0; i < zox_tst_array_threads_count; i++) {
        zox_delete(zox_tst_array_threads_writers[i]);
        zox_delete(zox_tst_array_threads_all[i]);
    }
}

static void zox_tsts_array_threads(ecs* world) {
    zoxd_arrayd(TstBytes);
    zoxd_entity2(TstBytesOf);
    zox_system(tst_array_threads_system, zoxp_update, [in] TstBytesOf);
    zox_tst_add("array_threads", zox_tst_array_threads_ready, zox_tst_array_threads_check, 10);
    zox_tst_set_setup("array_threads", NULL, 1);
    zox_tst_set_manual("array_threads");
}
