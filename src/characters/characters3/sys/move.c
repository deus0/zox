// The move (doc/plans/movement.md): a character walks by its MoveDirection and turns to its FaceDirection, written by its
//  player's input (controllers3/sys/movement.c) or its ai (ai/sys/move.c): by the same rules whoever wants it
//  - turning: by physics (a torque on its spin)
//  - the push: along its move in its own frame, each axis its power (move_power), held back while that
//    axis would pass its top speed (max_velocity3D); running, crouching, water and flying scale them; the speed stat
//    raises both, curved (fun/move.c speed_stat_curve)
//  - each axis's push trimmed to what lands it on its top speed, its drag counted (exact at any frame rate), not dropped
//    whole: dropped, at ~0.07s frames a push
//    was most of the top speed, so it was held back till friction stopped it, strafing in pulses (tst move_feel_10fps)
//  - kept as it was, for the same feel (tst move_feel): running scales only the side push (movement.x and .y):
//    forward runs on its top speed alone

// an axis's push this frame, trimmed so its velocity reaches its top speed and no further, with the drag it has
//  this frame (physics/fun: v' = v keep + a g, exact at any frame rate): velocity, the push already on it this frame,
//  the push wanted (all along the axis), its top speed
static inline float character3_axis_push(physics_step step, float velocity, float pushed, float push, float top) {
    if (!push || step.g <= 0) {
        return push;
    }
    const float limit = push > 0 ? top : -top;
    const float room = (limit - velocity * step.keep) / step.g - pushed;   // the push that lands on the top speed
    if (room * push <= 0) {
        return 0;       // at or past it already
    }
    return fabsf(room) < fabsf(push) ? room : push;
}

// its drag this frame, as physics3 steps it (its friction on the ground or in the air, none unfrictioned)
static inline physics_step character3_step(ecs* world, entity e) {
    return physics3_body_step(world, e);
}


void character3_move_system(iter* it) {
    zox_sys_on_begin();
    init_delta_time();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(MoveDirection);
    zox_sys_in(FaceDirection);
    zox_sys_in(Velocity3D);
    zox_sys_in(Omega3D);
    zox_sys_out(Rotation3D);
    zox_sys_out(Acceleration3D);
    zox_sys_out(Alpha3D);
    zox_sys_out(MovePush3D);
    zox_sys_in(GroundPush3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(MoveDirection, move);
        zox_sys_i(FaceDirection, face);
        zox_sys_i(Velocity3D, velocity);
        zox_sys_i(Omega3D, omega);
        zox_sys_o(Rotation3D, rotation);
        zox_sys_o(Acceleration3D, acceleration);
        zox_sys_o(Alpha3D, alpha);
        // on its own feet it only asks: they give what they can (bones/sys/stand.c)
        MovePush3D* asks = MovePush3D_ ? &MovePush3D_[i] : NULL;
        if (asks) {
            asks->value = float3_zero;
        }
        if (zox_has(e, DisableMovement)) {
            continue;
        }
        // its speed limits measured against its facing before it turns this frame (as the old move)
        const float4 facing = rotation->value;
        if (face->value.x || face->value.z) {
            physics3_face(rotation->value, alpha, omega->value, face->value, character_up(world, e));
        }
        if (!move->value.x && !move->value.z && !move->value.y) {
            continue;
        }
        const byte flying = zox_has(e, FlyMode) && zox_getv(e, FlyMode);
        const byte crouching = character3_crouching(world, e);
        const byte running = zox_has(e, Running) && !crouching;
        const float speed = character3_speed_scale(world, e);
        // its move in its own frame (as it now faces), each axis its power
        const float4 frame = rotation->value;
        const float3 local = float4_rotate_float3(float4_inverse(frame), move->value);
        float3 movement = { local.x * move_power.x * speed, 0, local.z * move_power.y * speed };
        if (running) {
            const float acceleration_scale = flying ? fly_run_acc_xz : run_accceleration;
            movement.x *= acceleration_scale;
            movement.y *= acceleration_scale;
        }
        // an axis asked past 1 (a headset's body catching its view up, movement.c player3_move_xr) may go that much
        //  faster, to half again: players' sticks never ask past 1
        const float2 top = character3_top_speed(world, e);
        const float2 max_speed = { top.x * clampf(fabsf(local.x), 1, 1.5f), top.y * clampf(fabsf(local.z), 1, 1.5f) };
        if (crouching) {
            movement.x *= crouch_speed;
            movement.z *= crouch_speed;
        }
        // its ground's grip (ice's little): its push as its drag, the same top speed, slower to it and to a stop
        //  one that floats swims, in strokes (floats)
        const float grip = physics3_grip(world, e) * (zox_has(e, FloatPulse) ? float_stroke(zox_getv(e, FloatPulse)) : 1);
        movement.x *= grip;
        movement.z *= grip;
        // along the ground: flat against its up (its gravity's, any way)
        const float3 up = character_up(world, e);
        const float3 push_z = physics3_flatten(float4_rotate_float3(frame, (float3) { 0, 0, movement.z }), up);
        const float3 push_x = physics3_flatten(float4_rotate_float3(frame, (float3) { movement.x, 0, 0 }), up);
        // held back while the axis would pass its top speed (its velocity and push measured as it faced)
        const float4 inverse = float4_inverse(facing);
        const float3 velocity_local = float4_rotate_float3(inverse, asks && GroundPush3D_ ? GroundPush3D_[i].value.means : velocity->value);
        const float3 acceleration_local = asks ? float3_zero : float4_rotate_float3(inverse, acceleration->value);
        const physics_step step = asks ? physics_step_new(physics3_drag(1, grip), (float) zox_delta_time) : character3_step(world, e);
        const float3 pushed = acceleration->value;
        const float push_forward = character3_axis_push(step, velocity_local.z, acceleration_local.z, movement.z, max_speed.y);
        const float push_side = character3_axis_push(step, velocity_local.x, acceleration_local.x, movement.x, max_speed.x);
        if (asks) {
            asks->value = float3_add(movement.z ? float3_scale(push_z, push_forward / movement.z) : float3_zero,
                movement.x ? float3_scale(push_x, push_side / movement.x) : float3_zero);
            continue;
        }
        if (movement.z) {
            acceleration->value = float3_add(acceleration->value, float3_scale(push_z, push_forward / movement.z));
        }
        if (movement.x) {
            acceleration->value = float3_add(acceleration->value, float3_scale(push_x, push_side / movement.x));
        }
        balance_meant(world, e, float3_scale(float3_sub(acceleration->value, pushed), step.g));
    }
    zox_sys_on_end();
} zoxd_system(character3_move_system);
