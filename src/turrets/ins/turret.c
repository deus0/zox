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

// a block's vox made its kind's turret: its mount under it and its head on that, gone with it
void vode_set_turret(ecs* world, entity e, entity block, entity terrain) {
    const entity model = zox_get_link(world, block, TurretHeadLink);
    if (!zox_valid(model)) {
        zox_loge("turret [%s] has no head", zox_getn(block));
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
}
