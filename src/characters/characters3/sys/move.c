// The move (doc/plans/movement.md): a character walks by its MoveDirection and turns to its FaceDirection, written by its
//  player's input (controllers3/sys/movement.c) or its ai (ai/sys/move.c): by the same rules whoever wants it
//  - turning: by physics (a torque on its spin)
//  - the push: along its move in its own frame, each axis its power (move_power), held back while that
//    axis would pass its top speed (max_velocity3D); running, crouching, water and flying scale them; the speed stat
//    raises both, curved (fun/move.c speed_stat_curve)
//  - each axis's push trimmed to what lands it on its top speed, its drag counted (exact at any frame rate), not dropped
//    whole: dropped, at ~0.07s frames a push
//    was most of the top speed, so it was held back till friction stopped it, strafing in pulses (tst move_feel_10fps)
//  - a game can have it steered instead (move_quick, set/move.c): one top speed any way it goes, quick to it, quicker to a stop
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

// steered (move_quick): its velocity across the ground brought to the one it wants, in a straight line, as hard as its legs can: more
//  to stop and turn back than to speed up. A shove isn't its own, it goes with it (balance_shove)
//  - the push for it this frame, its drag counted, so any frame rate goes the same way
static inline float3 character3_steer_push(physics_step step, float dt, float3 velocity, float3 wanted, float share, byte grounded) {
    const float speed = float3_length(velocity), top = float3_length(wanted);
    if (step.g <= 0 || (!top && (!grounded || !speed))) {
        return float3_zero;
    }
    const float3 off = float3_sub(wanted, velocity);
    const float away = float3_length(off);
    if (away < 1e-5f) {
        return float3_scale(velocity, (1 - step.keep) / step.g);
    }
    // how much of it is slowing down or turning
    const float against = top > 0 && speed > 0.01f ? (1 - float3_dot(velocity, wanted) / (speed * top)) * 0.5f : !top;
    const float hard = float_lerp(move_quick, move_brake, against) * share * (grounded ? 1 : move_air);
    // (its drag stops it too: never held back from that)
    const float most = fmaxf(hard * dt, top > 0 ? 0 : speed * (1 - step.keep));
    const float change = fminf(most, away * (1 - expf(-move_ease * dt)));
    const float3 then = float3_add(velocity, float3_scale(off, change / away));
    return float3_scale(float3_sub(then, float3_scale(velocity, step.keep)), 1 / step.g);
}

// of its top speed, going up this steep: a walker's speed up is its ground's (physics3_climb)
static inline float character3_climb_share(float up, float across) {
    const float steep = across > 0.1f ? up / across - 0.577f : 0;       // past 30 degrees
    return steep > 0 ? 1 / (1 + move_climb * steep) : 1;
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
        const byte flying = zox_has(e, FlyMode) && zox_getv(e, FlyMode);
        if (move_quick > 0 && !asks && !flying) {
            const float3 up = character_up(world, e);
            const float3 way = physics3_flatten(move->value, up);
            const float length = float3_length(way);
            const physics_step step = character3_step(world, e);
            const byte grounded = !zox_has(e, Grounded) || zox_getv(e, Grounded);
            const float3 across = physics3_flatten(velocity->value, up);
            const float top = character3_top_speed(world, e).y * (grounded ? character3_climb_share(float3_dot(velocity->value, up), float3_length(across)) : 1);
            const float3 walks = length > 0 ? float3_scale(way, top * fminf(1, length) / length) : float3_zero;
            const float3 wanted = float3_add(walks, balance_shove(world, e));
            const float3 push = character3_steer_push(step, (float) zox_delta_time, across, wanted,
                physics3_grip(world, e) * character3_speed_scale(world, e), grounded);
            acceleration->value = float3_add(acceleration->value, push);
            // (what's left of it past its drag: told of the push alone, at a steady walk its balance took the drag for a wall, and a
            //  shove from its side with it)
            balance_meant(world, e, float3_sub(float3_scale(push, step.g), float3_scale(across, 1 - step.keep)));
            continue;
        }
        if (!move->value.x && !move->value.z && !move->value.y) {
            continue;
        }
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
