// tst: npc_copies_walk, a copy walks by the move every character has, to where it's told its npc goes
//  - a bare body on a ground with no terrain, at 60 frames a second and at 10. It's told of a stroll the other way from how it faces,
//    then of a run across that, then of where it stopped
//  - it goes as told within a quarter of a metre once it's under way, by its MoveDirection, no more than a stick's, facing its way,
//    Running only as it runs. It ends just there and turned as told, asking for nothing more
//  - 2 metres late it runs till it's there. Held at one place it's put where it should be once that's 3 metres on
//  - with a height of its own (HeightItself) it goes there and stays as high as it is
//  - what moves it is its move alone: with that not run it stays
//  - run: bash bsh/tst.sh npc_copies_walk
#define zox_tst_ncw_seconds 4

static void zox_tst_ncw_step(ecs* world) {
    zox_current_time += zox_delta_time;
    zox_run(world, zox_id(share_steer_system));
    zox_run(world, zox_id(character3_steer_system));
    zox_tst_nf_step(world);
}

// so long on its own clock, no wait. If it ran in it
static byte zox_tst_ncw_run(ecs* world, entity e, double seconds) {
    byte ran = 0;
    for (double t = 0; t < seconds; t += zox_delta_time) {
        zox_tst_ncw_step(world);
        ran |= zox_has(e, Running);
    }
    return ran;
}

static float3 zox_tst_ncw_at(share_move told, double since) {
    return float3_add(told.place, float3_scale(told.velocity, since));
}

static void zox_tst_ncw_go(ecs* world, entity e, const char* name, float3 velocity, byte runs) {
    const share_move told = { .place = zox_getv(e, Position3D), .velocity = velocity, .facing = atan2f(velocity.x, velocity.z) };
    const double when = zox_current_time;
    zox_set(e, SteerTo, { { .told = told, .when = when } });
    float worst = 0, stick = 0;
    for (double t = 0; t < zox_tst_ncw_seconds; t += zox_delta_time) {
        zox_tst_ncw_step(world);
        const float off = float3_distance(zox_getv(e, Position3D), zox_tst_ncw_at(told, zox_current_time - when));
        worst = t > 1.5 ? float_max(worst, off) : worst;
        stick = float_max(stick, float3_length(zox_getv(e, MoveDirection)));
    }
    const float3 move = zox_getv(e, MoveDirection);
    zox_log("[tst] [metric] npc_copies_walk [%s] at [%.0f] fps: [%.3f] metres off at most, its stick [%.2f] and [%.2f] at most", name,
        1 / zox_delta_time, worst, float3_length(move), stick);
    zox_tst_check(worst < 0.25f, "[%s] it was [%.2f] metres off", name, worst);
    zox_tst_check(float3_dot(move, velocity) > 0.05f && stick < 1.001f, "[%s] its stick is [%.2f] along its way, [%.2f] at most", name,
        float3_dot(move, velocity) / float3_length(velocity), stick);
    zox_tst_check(fabsf(share_angle(share_facing_of(zox_getv(e, Rotation3D)) - told.facing)) < 0.1f, "[%s] it doesn't face its way", name);
    zox_tst_check(zox_has(e, Running) == runs, "[%s] it %s", name, runs ? "walks" : "runs");
}

static void zox_tst_ncw_late(ecs* world, entity e) {
    const float3 velocity = { 0.77f, 0, 0 }, from = zox_getv(e, Position3D);
    const share_move told = { .place = { from.x + 2, from.y, from.z }, .velocity = velocity, .facing = atan2f(1, 0) };
    double when = zox_current_time;
    zox_set(e, SteerTo, { { .told = told, .when = when } });
    const byte ran = zox_tst_ncw_run(world, e, zox_tst_ncw_seconds);
    const float off = float3_distance(zox_getv(e, Position3D), zox_tst_ncw_at(told, zox_current_time - when));
    zox_tst_check(ran && !zox_has(e, Running) && off < 0.25f, "2 metres late it %s, it's [%.2f] metres off after 4 seconds",
        ran ? "ran" : "walked", off);
    const float3 held = zox_getv(e, Position3D);
    const share_move on = { .place = held, .velocity = velocity, .facing = told.facing };
    when = zox_current_time;
    zox_set(e, SteerTo, { { .told = on, .when = when } });
    float worst = 0;
    for (double t = 0; t < share_guess_seconds - 0.2; t += zox_delta_time) {
        zox_tst_ncw_step(world);
        const float3 is = zox_getv(e, Position3D);
        worst = float_max(worst, float3_distance(is, zox_tst_ncw_at(on, zox_current_time - when)));
        if (is.x < held.x + 2) {
            zox_setv(e, Position3D, held);
            zox_setv(e, Velocity3D, float3_zero);
        }
    }
    zox_tst_check(worst < share_steer_far_walks + 0.5f && zox_getv(e, Position3D).x > held.x + 2, "held, it was [%.2f] metres off", worst);
}

static byte zox_tst_npc_copies_walk_ready(ecs* world) {
    const double delta = zox_delta_time, time = zox_current_time;
    for (int f = 0; f < 2; f++) {
        zox_delta_time = zox_tst_nf_frames[f];
        const entity e = zox_tst_nf_npc(world, 1, zox_behaviour_idle, float3_zero);
        zox_remove(e, Npc);
        zox_add(e, WalksItself);
        zox_tst_ncw_go(world, e, "a stroll", (float3) { 0, 0, -0.77f }, 0);
        zox_tst_ncw_go(world, e, "a run", (float3) { 2.4f, 0, 0 }, 1);
        const float3 there = float3_add(zox_getv(e, Position3D), (float3) { 0.6f, 0, 0.1f });
        const float4 rotation = quaternion_from_axis_angle(float3_up, 2.5f);
        share_steer_rest(world, e, there, rotation);
        zox_tst_ncw_run(world, e, 1.5);
        zox_tst_check(float3_equals(zox_getv(e, Position3D), there) && !float3_length(zox_getv(e, MoveDirection)) &&
            !float3_length(zox_getv(e, FaceDirection)) && !zox_has(e, Running), "stopped, it's [%.3f] metres off, its stick [%.3f]",
            float3_distance(zox_getv(e, Position3D), there), float3_length(zox_getv(e, MoveDirection)));
        zox_tst_check(fabsf(share_angle(share_facing_of(zox_getv(e, Rotation3D)) - 2.5f)) < 0.02f, "stopped, it's turned otherwise");
        // its move alone
        zox_set(e, SteerTo, { { .told = { .place = there, .velocity = { 1, 0, 0 } }, .when = zox_current_time } });
        zox_run(world, zox_id(share_steer_system));
        zox_tst_check(!zox_getv(e, Acceleration3D).x && !zox_getv(e, Acceleration3D).z, "it's pushed along, not by its move");
        // late: it runs till it isn't. Held where it is, as by a door shut here and open there, it's put where it goes
        zox_tst_ncw_late(world, e);
        // a height of its own is let be, and is nothing to tell of
        zox_add(e, HeightItself);
        const float3 at = zox_getv(e, Position3D);
        const float3 low = { at.x + 0.3f, at.y - 0.5f, at.z };
        share_steer_rest(world, e, low, rotation);
        zox_tst_ncw_run(world, e, 1.5);
        const float3 is = zox_getv(e, Position3D);
        zox_tst_check(float3_length(zox_getv(e, Velocity3D)) < 1e-4f,
            "put where it rests it slides at [%f] metres a second", float3_length(zox_getv(e, Velocity3D)));
        zox_tst_check(is.x == low.x && is.z == low.z && is.y > at.y - 0.1f, "its height is its own, it was put [%.2f] metres lower and is [%f] off", at.y - is.y, float3_distance((float3) { is.x, 0, is.z }, (float3) { low.x, 0, low.z }));
        zox_tst_check(!share_is_in_air(world, e) && !share_off(world, e, is, low).y, "a height of its own is told");
        zox_delete(e);
    }
    zox_delta_time = delta;
    zox_current_time = time;
    return 1;
}
