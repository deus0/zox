// a part of a turret under parent, placed there till the hierarchy does
static entity spawn_turret_part(ecs* world, entity prefab, entity parent, entity terrain, place3 place, float2 motor) {
    const entity e = zox_ins(world, prefab);
    zox_set_parent_non_fragment(world, e, parent);
    zox_link(world, e, ClockLink, terrain);
    zox_setv(e, TurretMotor, motor);
    zox_setv(e, Position3D, place.position);
    zox_setv(e, Rotation3D, place.rotation);
    return e;
}

// its level and xp, as a character's: what it kills gives it xp (stats)
static void spawn_turret_soul(ecs* world, entity turret, turret_data data) {
    const entity soul = spawn_stat_level(world, turret, prefab_stat_level, data.level);
    zox_add(soul, StatSoul);
    zox_setv(soul, ExperienceValue, data.experience);
    zox_setv(soul, ExperienceMax, experience_max_at(data.level));
}

// a block's vox made its kind's turret: its mount under it and its head on that, gone with it
void vode_set_turret(ecs* world, entity e, entity block, entity terrain) {
    const entity model = zox_get_link(world, block, TurretHeadLink), attack = zox_get_link(world, block, TurretSkillLink);
    if (!zox_valid(model) || !zox_valid(attack)) {
        zox_loge("turret [%s] has no head or no skill", zox_getn(block));
        return;
    }
    const float2 motor = zox_getv(block, TurretMotor);
    const float4 rotation = zox_has(e, Rotation3D) ? zox_getv(e, Rotation3D) : quaternion_identity;     // unturned it has none
    const place3 place = { zox_getv(e, Position3D), rotation, float3_one };
    zox_setv(e, Rotation3D, rotation);
    zox_add(e, Turret);
    zox_setv(e, Target, 0);
    zox_setv(e, TargetPosition, float3_add(place.position, float4_rotate_float3(rotation, turret_ahead)));
    zox_setv(e, RadiusFloat, zox_getv(block, RadiusFloat) * zox_getv(terrain, BlockScale));
    const entity mount = spawn_turret_part(world, prefab_turret_mount, e, terrain, place, motor);
    const entity head = spawn_turret_part(world, prefab_turret_head, mount, terrain, place, motor);
    zox_link(world, head, ModelLink, model);
    zox_setv(head, MaxRenderDepth, zox_getv(model, MaxRenderDepth));
    zox_setv(head, RenderDepth, zox_getv(e, RenderDepth));
    // it fires from its barrel's end, half a block from its middle
    zox_setv(head, Muzzle, float3_scale(turret_ahead, 0.5f * zox_getv(terrain, BlockScale)));
    zox_link(world, e, MuzzleLink, head);
    zox_link(world, e, TerrainLink, terrain);       // what its shots fly in
    const turret_data data = turret_data_of(world, e);
    turret_set_damage(world, spawn_user_skill(world, e, attack), attack, data.level);
    zox_setv(e, StatValue, turret_health(world, block, data.level));    // what a hit takes from (block_damage_queue_system)
    spawn_turret_soul(world, e, data);
    turret_side(world, e, data.placer);
}
