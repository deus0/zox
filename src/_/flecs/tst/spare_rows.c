// tst: flecs_spare_rows, rows left over when a table's are shared out go round the workers by table (flecs patch spare rows)
//  - worlds of their own with 4 and 16 workers, and 64 tables of one entity: every worker has some, not the main thread all of them
//  - a row has one worker between merges: two systems after each other run it on the same one (doc/engine/thread_safety.md)
//  - every row runs once a system, in a table of 5 too
//  - run: bash bsh/tst.sh flecs_spare_rows
#define zox_tst_sr_threads_max 16
#define zox_tst_sr_tables 64
#define zox_tst_sr_rows (zox_tst_sr_tables + 5)

typedef struct {
    int row;
} zox_tst_sr_row;

static int zox_tst_sr_worker[2][zox_tst_sr_rows], zox_tst_sr_runs[2][zox_tst_sr_rows];

static void zox_tst_sr_system(iter* it) {
    const zox_tst_sr_row* rows = ecs_field(it, zox_tst_sr_row, 0);
    const int system = (int) (size_t) it->ctx;
    for (int i = 0; i < it->count; i++) {
        zox_tst_sr_worker[system][rows[i].row] = zox_stage_index(it->stage);
        zox_tst_sr_runs[system][rows[i].row]++;     // its own worker's alone
    }
}

static void zox_tst_sr_share(const int threads) {
    ecs* world = ecs_init();
    ecs_set_threads(world, threads);
    ecs_component_desc_t component = { .entity = ecs_new(world), .type = { .size = sizeof(zox_tst_sr_row), .alignment = 4 } };
    const entity row = ecs_component_init(world, &component);
    for (int i = 0; i < zox_tst_sr_rows; i++) {
        const entity e = ecs_new(world);
        const zox_tst_sr_row value = { i };
        ecs_set_id(world, e, row, sizeof(value), &value);
        if (i < zox_tst_sr_tables) {
            ecs_add_id(world, e, ecs_new(world));   // a table of its own
        }
    }
    for (int i = 0; i < 2; i++) {
        ecs_system_desc_t desc = { .callback = zox_tst_sr_system, .phase = EcsOnUpdate, .multi_threaded = 1, .ctx = (void*) (size_t) i };
        desc.query.terms[0].id = row;
        ecs_system_init(world, &desc);
    }
    memset(zox_tst_sr_runs, 0, sizeof(zox_tst_sr_runs));
    ecs_progress(world, 0);
    int had[zox_tst_sr_threads_max] = { 0 };
    for (int i = 0; i < zox_tst_sr_rows; i++) {
        zox_tst_check(zox_tst_sr_runs[0][i] == 1 && zox_tst_sr_runs[1][i] == 1, "row [%i] ran [%i] and [%i] times", i,
            zox_tst_sr_runs[0][i], zox_tst_sr_runs[1][i]);
        zox_tst_check(zox_tst_sr_worker[0][i] == zox_tst_sr_worker[1][i], "row [%i] is worker [%i]'s, then [%i]'s", i,
            zox_tst_sr_worker[0][i], zox_tst_sr_worker[1][i]);
        had[zox_tst_sr_worker[0][i]] += i < zox_tst_sr_tables;
    }
    for (int i = 0; i < threads; i++) {
        zox_tst_check(had[i] == zox_tst_sr_tables / threads, "worker [%i] of [%i] has [%i] of the [%i] tables of one", i, threads,
            had[i], zox_tst_sr_tables);
    }
    ecs_fini(world);
}

static void zox_tst_flecs_spare_rows_check(ecs* world) {
    (void) world;
    zox_tst_sr_share(4);
    zox_tst_sr_share(zox_tst_sr_threads_max);
}
