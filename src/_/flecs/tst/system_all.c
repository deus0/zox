// tst: flecs_system_all, a system made with zox_system_immediate_all is called once however many tables its rows are in
//  - 6 bare entities in 3 tables (a value, some with a tag more): one call sees all six
//  - it adds their values up, and once its iterator is done spawns one for each in one batch, which are there in that same call
#define zox_tst_system_all_rows 6
zoxc_int(TstAllValue);
zox_tag(TstAllOne);
zox_tag(TstAllTwo);
zox_tag(TstAllMade);
static int zox_tst_system_all_calls, zox_tst_system_all_tables, zox_tst_system_all_seen, zox_tst_system_all_sum, zox_tst_system_all_there;

void tst_system_all_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    zox_tst_system_all_calls++;
    TstAllValue values[zox_tst_system_all_rows] = { 0 };
    int count = 0;
    while (zox_sys_next()) {
        zox_sys_begin();
        zox_sys_in(TstAllValue);
        zox_tst_system_all_tables++;
        for (int i = 0; i < it->count; i++) {
            zox_sys_i(TstAllValue, value);
            zox_tst_system_all_sum += value->value;
            if (count < zox_tst_system_all_rows) {
                values[count].value = value->value;
            }
            count++;
        }
    }
    zox_tst_system_all_seen += count;
    if (count == zox_tst_system_all_rows) {
        const ecs_id_t ids[] = { TstAllMade, zox_id(TstAllValue) };
        void* data[] = { NULL, values };
        zox_bulk_spawn(world, count, ids, data, 2);
    }
    zox_tst_system_all_there = zox_count_types(TstAllMade);
    zox_sys_on_end();
} zoxd_system(tst_system_all_system);

static void zox_tst_system_all_check(ecs* world) {
    entity rows[zox_tst_system_all_rows];
    for (int i = 0; i < zox_tst_system_all_rows; i++) {
        rows[i] = zox_new();
        zox_setv(rows[i], TstAllValue, 1 << i);
        if (i % 3 == 1) {
            zox_add(rows[i], TstAllOne);
        } else if (i % 3 == 2) {
            zox_add(rows[i], TstAllTwo);
        }
    }
    zox_run(world, zox_id(tst_system_all_system));
    zox_tst_check(zox_tst_system_all_calls == 1, "called [%i] times for its rows, not once", zox_tst_system_all_calls);
    zox_tst_check(zox_tst_system_all_tables == 3, "went through [%i] tables, not 3", zox_tst_system_all_tables);
    zox_tst_check(zox_tst_system_all_seen == zox_tst_system_all_rows && zox_tst_system_all_sum == 63,
        "saw [%i] rows, their values [%i] together, not [%i] and 63", zox_tst_system_all_seen, zox_tst_system_all_sum, zox_tst_system_all_rows);
    zox_tst_check(zox_tst_system_all_there == zox_tst_system_all_rows, "[%i] of its batch of [%i] were there in the same call",
        zox_tst_system_all_there, zox_tst_system_all_rows);
    int sum = 0;
    zox_each_begin(TstAllMade);
        sum += zox_getv(e, TstAllValue);
        zox_delete(e);
    zox_each_end();
    zox_tst_check(sum == 63, "the batch's values are [%i] together, not 63", sum);
    for (int i = 0; i < zox_tst_system_all_rows; i++) {
        zox_delete(rows[i]);
    }
}

static void zox_tsts_system_all(ecs* world) {
    zoxd_int(TstAllValue);
    zoxd_tag(TstAllOne);
    zoxd_tag(TstAllTwo);
    zoxd_tag(TstAllMade);
    zox_system_immediate_all(tst_system_all_system, zoxp_writable, [in] TstAllValue, [none] !TstAllMade);
    zox_disable(zox_id(tst_system_all_system));    // run by its test
    zox_tst_add("flecs_system_all", zox_tst_rules_ready, zox_tst_system_all_check, 10);
    zox_tst_set_setup("flecs_system_all", NULL, 1);
    zox_tst_set_manual("flecs_system_all");
}
