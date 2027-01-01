// a turret: whoever it has had in sight for a moment is shot. A crate in the way is a shield, one carried too
#define level_turret_aims 0.45f     // seconds in sight
#define level_turret_eye 0.32f      // metres over its middle, and out of it
#define level_turret_out 0.3f

// how far along from one place to another something's in the way, 1 nothing is
static float level_turret_sees(ecs* world, const collider_boxes3* boxes, float3 from, float3 to) {
    float along = 1, at;
    float3 normal;
    collider_boxes3_ray(boxes, from, to, &along, &normal);
    zox_each_begin(Loose3D);
        const obb box = obb_new(zox_getv(e, Position3D), zox_getv(e, Rotation3D), zox_getv(e, Bounds3D));
        along = obb_ray(&box, from, to, &at, &normal) ? fminf(along, at) : along;
    zox_each_end();
    return along;
}

void level_turret_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    init_delta_time();
    collider_boxes3 boxes = collider_boxes3_gather(world);
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Rotation3D);
    zox_sys_in(LevelReach);
    zox_sys_in(LevelWide);
    zox_sys_out(LevelAims);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Rotation3D, rotation);
        zox_sys_i(LevelReach, reach);
        zox_sys_i(LevelWide, wide);
        zox_sys_o(LevelAims, aims);
        const float3 front = float4_rotate_float3(rotation->value, float3_forward);
        const float3 eye = float3_add(position->value, float3_add(float3_scale(front, level_turret_out), (float3) { 0, level_turret_eye, 0 }));
        float3 at = float3_add(eye, float3_scale(front, reach->value));
        entity seen = 0;
        const byte shut = zox_has(e, LevelPowered);
        zox_each_begin(CapsuleBody);
            const float3 to = zox_getv(e, Position3D), way = float3_sub(to, eye);
            const float away = float3_length(way);
            if (shut || seen || !zox_has(e, Character3) || away > reach->value || float3_dot(way, front) < cosf(wide->value * degreesToRadians) * away ||
                level_turret_sees(world, &boxes, eye, to) < 1) {
                continue;
            }
            seen = e;
            at = to;
        zox_each_end();
        aims->value = seen ? aims->value + (float) delta_time : 0;
        if (aims->value > level_turret_aims) {
            aims->value = 0;
            zox_add(seen, LevelShot);       // (eve/_.c)
        }
        // its beam, to who it has in sight or as far as it sees ahead
        const entity beam = zox_get_link(world, e, LevelBeamLink);
        if (zox_valid(beam)) {
            const float3 way = float3_scale(float3_sub(at, eye), seen ? 1 : level_turret_sees(world, &boxes, eye, at));
            const float length = fmaxf(0.01f, float3_length(way));
            zox_setv(beam, Position3D, float3_add(eye, float3_scale(way, 0.5f)));
            zox_setv(beam, Rotation3D, quaternion_from_normal_up(float3_scale(way, 1 / length), float3_up));
            zox_setv(beam, Scale3, ((float3) { shut ? 0 : 1, shut ? 0 : 1, shut ? 0 : length }));
        }
    }
    collider_boxes3_dispose(&boxes);
    zox_sys_on_end();
} zoxd_system(level_turret_system);
