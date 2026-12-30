// A beam at once from its user's muzzle to what it aims at (RaycastAim), else straight on, as far as SkillRange
//  - the first character in its way is hurt once by skill_hit. A block ends it and stays whole
//  - it's seen for a moment in its skill's colour (fun/beam.c)
void laser_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Activate);
    zox_sys_in(SkillRange);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e()
        zox_sys_i(Activate, active);
        zox_sys_i(SkillRange, range);
        if (active->value != zox_dirty_active) {
            continue;
        }
        const entity user = zox_get_parent(world, e);
        if (!zox_valid(user)) {
            zox_loge("Skill has Invalid User [%s]",
                zox_get_name(e));
            continue;
        }
        if (zox_has(user, Dead)) {
            continue;
        }
        if (!skill_pay_cost(world, e, user)) {
            continue;
        }
        float3 position;
        float4 rotation;
        user_shoot_point(world, user, &position, &rotation);
        const float3 way = user_aim_way(world, user, position, rotation);
        const entity terrain = zox_get_link(world, user, TerrainLink);
        RaycastVoxelData data = { 0 };
        CharacterRaycast character_raycast = { 0 };
        const byte result = skill_raycast(world, user, terrain, position, way, range->value, &data, &character_raycast);
        if (result == rayhit_character) {
            skill_hit(world, e, user, data.chunk, way);
        }
        const float3 end = result == rayhit_none ?
            float3_add(position, float3_scale(way, range->value)) :
            data.hit;
        const color beam_color = zox_has(e, Color) ?
            zox_getv(e, Color) :
            color_white;
        spawn_beam(world, position, end, beam_color, result != rayhit_none);
    }
    zox_sys_on_end();
} zoxd_system(laser_system);
