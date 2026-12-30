#include "auto.c"

// a summoning skill used: as many as it keeps are out
void summon2_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_query();
    zox_sys_begin();
    zox_sys_in(Activate);
    zox_sys_in(SkillCount);
    zox_sys_in(SkillTether);
    for (int i = 0; spawn_summoned2 && i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Activate, active);
        zox_sys_i(SkillCount, most);
        zox_sys_i(SkillTether, tether);
        const entity user = zox_get_parent(world, e);
        if (active->value != zox_dirty_active || !zox_valid(user) || !zox_has(user, Position2) || zox_has(user, Dead)) {
            continue;
        }
        const entity terrain = zox_get_link(world, user, TerrainLink);
        const float tile = zox_valid(terrain) ? zox_getv(terrain, Scale1) : 1;
        const float2 at = zox_getv(user, Position2);
        int count = 0;
        zox_sys_query_begin();
        while (zox_sys_query_loop()) {
            zox_sys_begin_2();
            zox_sys_in_2(Position2);
            for (int j = 0; j < it2.count; j++) {
                zox_sys_e_2();
                zox_sys_i_2(Position2, position2);
                if (zox_get_link(world, e2, SummonedBy) != e || zox_has(e2, Dead)) {
                    continue;
                }
                if (float2_distance(position2->value, at) > tether->value * tile) {
                    zox_delete(e2);
                } else {
                    count++;
                }
            }
        }
        zox_sys_query_end();
        for (; count < most->value; count++) {
            summon2(world, e, user, tile);
        }
    }
    zox_sys_on_end();
} zoxd_system(summon2_system);

static void zox_systems_skills2(ecs* world) {
    zox_filter(
        summoned2,
        [in] transforms2.Position2,
        [none] skills2.Summoned2
    );
    zox_system_ctx_1(
        summon2_system,
        zoxp_spawn,
        summoned2,
        [in] timers.Activate,
        [in] skills.SkillCount,
        [in] skills2.SkillTether,
        [none] skills2.SkillSummons
    );
    zox_system(
        auto_actions_system,
        zoxp_contacts,
        [in] core.Target,
        [none] skills2.AutoActions
    );
}
