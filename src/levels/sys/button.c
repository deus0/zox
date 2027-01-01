// a button's on for its seconds after it's pushed, pushed in meanwhile
#define level_button_in 0.03f       // metres

void level_button_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    init_delta_time();
    zox_sys_begin();
    zox_sys_in(LevelRest);
    zox_sys_in(Rotation3D);
    zox_sys_out(LevelHeld);
    zox_sys_out(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(LevelRest, rest);
        zox_sys_i(Rotation3D, rotation);
        zox_sys_o(LevelHeld, held);
        zox_sys_o(Position3D, position);
        held->value = fmaxf(0, held->value - (float) delta_time);
        const byte on = held->value > 0;
        const float3 to = float3_add(rest->value, float4_rotate_float3(rotation->value, (float3) { 0, 0, on ? -level_button_in : 0 }));
        position->value = float3_add(position->value, float3_scale(float3_sub(to, position->value), fminf(1, (float) delta_time * 20)));
        level_switch_set(world, e, on);
    }
    zox_sys_on_end();
} zoxd_system(level_button_system);

// the button a character would push: the closest ahead of it in reach, with nothing solid between. 0 none
entity level_button_ahead(ecs* world, entity character, float reach) {
    const float3 at = zox_getv(character, Position3D), front = float4_rotate_float3(zox_getv(character, Rotation3D), float3_forward);
    collider_boxes3 boxes = collider_boxes3_gather(world);
    entity found = 0;
    float closest = reach;
    zox_each_begin(LevelButton);
        const float3 to = float3_add(zox_getv(e, LevelRest), float4_rotate_float3(zox_getv(e, Rotation3D), (float3) { 0, 0, 0.1f }));
        const float3 way = float3_sub(to, at);
        float along;
        float3 normal;
        const float away = hypotf(way.x, way.z);
        if (away < closest && fabsf(way.y) < reach && way.x * front.x + way.z * front.z > 0 && collider_boxes3_ray(&boxes, at, to, &along, &normal) < 0) {
            closest = away;
            found = e;
        }
    zox_each_end();
    collider_boxes3_dispose(&boxes);
    return found;
}

// pushes the one ahead: 0 if there's none
byte level_button_push(ecs* world, entity character, float reach) {
    const entity e = level_button_ahead(world, character, reach);
    if (!e) {
        return 0;
    }
    const float seconds = zox_getv(e, LevelSeconds);
    zox_setv(e, LevelHeld, seconds > 0 ? seconds : FLT_MAX);
    return 1;
}
