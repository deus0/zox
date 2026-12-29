// a copy of another machine's character walks as one here does: by its MoveDirection and FaceDirection, so all that asks for those sees
//  it walk, and its balance takes its steps for its own (WalksItself)
//  - where it's to be by now and how fast is sharing's to say (sharing/fun/steer.c). What push has it there this frame is asked of its move
//    (sys/move.c), as much as a stick can: no more than it could push itself
//  - it runs if it's told of as faster than it walks, or is late: at its walk it would stay as late as it is
#define character3_steer_least 0.02f        // of a stick: less is standing
#define character3_steer_late 1.0f          // metres behind it runs from
#define character3_steer_caught 0.25f       // and to
void character3_steer_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SteerTo);
    zox_sys_in(Position3D);
    zox_sys_in(Rotation3D);
    zox_sys_in(Velocity3D);
    zox_sys_out(MoveDirection);
    zox_sys_out(FaceDirection);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SteerTo, to);
        zox_sys_i(Position3D, position);
        zox_sys_i(Rotation3D, rotation);
        zox_sys_i(Velocity3D, velocity);
        zox_sys_o(MoveDirection, move);
        zox_sys_o(FaceDirection, face);
        const share_steering by = share_steer_by(world, e, &to->value, position->value, zox_current_time);
        const float3 way = share_way(to->value.told.facing), front = share_way(share_facing_of(rotation->value));
        const byte turned = to->value.rest && float3_dot(way, front) > cosf(share_steer_turned);
        face->value = turned ? float3_zero : way;
        const byte running = zox_has(e, Running);
        const float walk = character3_top_speed(world, e).y / (running ? run_speed : 1);
        const float late = to->value.rest ? 0 : float3_length(by.off);
        const byte runs = float3_length(to->value.told.velocity) > walk * 1.05f || late > (running ? character3_steer_caught : character3_steer_late);
        if (runs != running) {
            zox_set_tag(e, Running, runs);
        }
        if (to->value.rest && !float3_length(by.off)) {
            move->value = float3_zero;      // it's there
            continue;
        }
        const physics_step step = character3_step(world, e);
        const float grip = physics3_grip(world, e) * character3_speed_scale(world, e);
        if (step.g <= 0 || grip <= 0) {
            continue;
        }
        const float3 push = float3_scale(float3_sub(by.velocity, float3_scale(velocity->value, step.keep)), 1 / step.g);
        const float3 local = float4_rotate_float3(float4_inverse(rotation->value), physics3_flatten(push, character_up(world, e)));
        const float3 stick = { local.x / (move_power.x * grip), 0, local.z / (move_power.y * grip) };
        const float length = float3_length(stick);
        move->value = length < character3_steer_least ? float3_zero :
            float4_rotate_float3(rotation->value, float3_scale(stick, length > 1 ? 1 / length : 1));
    }
    zox_sys_on_end();
} zoxd_system(character3_steer_system);
