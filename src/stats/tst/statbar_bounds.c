// tst: statbar_bounds, a stat's bar is never wider than its bar or under nothing (statbar_system), what its front's width comes from
//  - run: bash bsh/tst.sh statbar_bounds
static void zox_tst_statbar_bounds_check(ecs* world) {
    // value, its most, the level: over its most, a most not set yet, both 0, under 0, half
    const float3 cases[] = { { 15, 10, 1 }, { 5, 0, 0 }, { 0, 0, 0 }, { -5, 10, 0 }, { 5, 10, 0.5f } };
    for (byte i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        const entity stat = zox_new();
        zox_add(stat, StatState);
        zox_setv(stat, StatValue, cases[i].x);
        zox_setv(stat, StatValueMax, cases[i].y);
        const entity bar = zox_new();
        zox_add(bar, Statbar);
        zox_setv(bar, BarLevel, 0.25f);
        zox_link(world, bar, StatLink, stat);
        zox_run(world, zox_id(statbar_system));
        zox_tst_check(zox_getv(bar, BarLevel) == cases[i].z, "[%f] of [%f] is [%f] of its bar, not [%f]", cases[i].x, cases[i].y,
            zox_getv(bar, BarLevel), cases[i].z);
        zox_delete(bar);
        zox_delete(stat);
    }
}
