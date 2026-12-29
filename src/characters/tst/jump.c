// tst: jump_asked, jump_landed, jump_strokes: a jump from its asking to its landing (characters/jump), on bare characters, 3D
//  and 2D, whose ground is set by hand; only the systems of a jump run on them, at 240, 60 and 10 frames a second
//  - jump_asked: on the ground it's answered once and pushes up as hard whatever the frames' length; asked again as it's
//    pushed, in the air or held still (DisableMovement) it isn't, and the ask is gone each time
//  - jump_landed: it lands once, on ground it's on after its push, not on the ground it leaves; then it can jump again, a 2D
//    one after zox_jump_land_time2, in seconds (it was counted in frames, longer the slower they were)
//  - jump_strokes: in water it's pushed up a frame each time it's asked, with no jump begun
//  - jump_no_time: a frame of no time as it's pushed (a minimised window's clock) pushes by nothing, and it jumps as high after
//  - run: bash bsh/tst.sh jump_landed
static const double zox_tst_jump_frames[] = { 1.0 / 240, 1.0 / 60, 0.1 };
static int zox_tst_jumps_seen, zox_tst_lands_seen;

static void zox_tst_jumped_event(iter* it) {
    zox_tst_jumps_seen += it->count;
}

static void zox_tst_landed_event(iter* it) {
    zox_tst_lands_seen += it->count;
}

static entity zox_tst_jumper(ecs* world, byte flat) {
    const entity e = zox_new();
    zox_add(e, SilentJumper);
    zox_setv(e, Grounded, ground_state_grounded);
    if (flat) {
        zox_setv(e, Velocity2D, float2_zero);
        zox_setv(e, Acceleration2D, float2_zero);
        set_character2_jumper(world, e, 10);
    } else {
        zox_setv(e, Velocity3D, float3_zero);
        zox_setv(e, Acceleration3D, float3_zero);
        zox_setv(e, Gravity3D, ((float3) { 0, -10, 0 }));
    }
    return e;
}

// a frame of its jump, the speed it's given up
static float zox_tst_jump_step(ecs* world, entity e, byte flat) {
    zox_run(world, zox_id(jump_land_system));
    zox_run(world, zox_id(jump_force_system));
    zox_run(world, zox_id(jump2_force_system));
    const float push = flat ? zox_getv(e, Acceleration2D).y : zox_getv(e, Acceleration3D).y;
    if (flat) {
        zox_setv(e, Acceleration2D, float2_zero);
    } else {
        zox_setv(e, Acceleration3D, float3_zero);
    }
    return push * zox_delta_time;
}

// all of its push, from the ground
static float zox_tst_jump_pushed(ecs* world, entity e, byte flat) {
    float speed = 0;
    for (int i = 0; i < 1000 && zox_getv(e, Jump) > 0; i++) {
        speed += zox_tst_jump_step(world, e, flat);
    }
    return speed;
}

static byte zox_tst_jump_ask(ecs* world, entity e) {
    const int before = zox_tst_jumps_seen;
    zox_add(e, TriggerJump);
    zox_tst_check(!zox_has(e, TriggerJump), "a jump asked for was left on");
    return zox_tst_jumps_seen - before;
}

static void zox_tst_jump_asked_check(ecs* world) {
    const double dt = zox_delta_time;
    zox_on_add(zox_tst_jumped_event, [none] jumps.Jumped);
    for (byte f = 0; f < 6; f++) {
        const byte flat = f % 2;
        zox_delta_time = zox_tst_jump_frames[f / 2];
        const entity e = zox_tst_jumper(world, flat);
        zox_add(e, DisableMovement);
        zox_tst_check(!zox_tst_jump_ask(world, e), "held still it jumped");
        zox_remove(e, DisableMovement);
        zox_setv(e, Grounded, ground_state_air);
        zox_tst_check(!zox_tst_jump_ask(world, e), "in the air it jumped");
        zox_setv(e, Grounded, ground_state_grounded);
        zox_tst_check(zox_tst_jump_ask(world, e) == 1, "on the ground it was asked to jump and didn't");
        zox_tst_check(!zox_tst_jump_ask(world, e), "jumping, it began again");
        const float speed = zox_tst_jump_pushed(world, e, flat);
        // a 2D one's kick is by its height and its frame (sys/force2.c)
        zox_tst_check(flat ? speed > 0 : fabsf(speed - zox_jump_power) < 0.01f, "at [%.4f] a frame it was pushed [%.2f]m/s", zox_delta_time, speed);
        zox_tst_check(!zox_tst_jump_ask(world, e), "its push done, its body not moved yet, it jumped again");
        zox_setv(e, Grounded, ground_state_air);
        zox_tst_check(!zox_tst_jump_ask(world, e), "in the air it jumped");
        zox_delete(e);
    }
    zox_delete(zox_lookup(world, "zox_tst_jumped_event"));
    zox_delta_time = dt;
}

static void zox_tst_jump_landed_check(ecs* world) {
    const double dt = zox_delta_time;
    zox_on_add(zox_tst_landed_event, [none] jumps.Landed);
    for (byte f = 0; f < 6; f++) {
        const byte flat = f % 2;
        zox_delta_time = zox_tst_jump_frames[f / 2];
        const entity e = zox_tst_jumper(world, flat);
        zox_tst_lands_seen = 0;
        zox_add(e, TriggerJump);
        zox_tst_jump_pushed(world, e, flat);
        const byte leaves[] = { ground_state_leaving, ground_state_air, ground_state_air };
        for (byte i = 0; i < 3; i++) {
            zox_setv(e, Grounded, leaves[i]);
            zox_tst_jump_step(world, e, flat);
        }
        zox_tst_check(!zox_tst_lands_seen, "it landed as it left the ground");
        zox_setv(e, Grounded, ground_state_grounded);
        zox_tst_check(!get_character_can_jump(world, e), "it could jump before it landed");
        double landing = 0;
        do {
            zox_tst_jump_step(world, e, flat);
            landing += zox_delta_time;
        } while (!get_character_can_jump(world, e) && landing < 10);
        const double wait = flat ? zox_jump_land_time2 : 0;
        zox_tst_check(landing >= wait && landing <= wait + zox_delta_time * 1.01, "at [%.4f] a frame it could jump [%.3f]s after it landed, not [%.3f]",
            zox_delta_time, landing, wait);
        for (byte i = 0; i < 3; i++) {
            zox_tst_jump_step(world, e, flat);
        }
        zox_tst_check(zox_tst_lands_seen == 1, "it landed [%i] times", zox_tst_lands_seen);
        zox_delete(e);
    }
    zox_delete(zox_lookup(world, "zox_tst_landed_event"));
    zox_delta_time = dt;
}

static void zox_tst_jump_strokes_check(ecs* world) {
    const entity e = zox_tst_jumper(world, 0);
    zox_setv(e, Grounded, ground_state_air);
    zox_add(e, InWater);
    for (byte i = 0; i < 2; i++) {
        zox_setv(e, Acceleration3D, float3_zero);
        zox_add(e, TriggerJump);
        zox_tst_check(!zox_has(e, TriggerJump) && zox_getv(e, Acceleration3D).y > 0, "stroke [%i] pushed it [%.2f]", i, zox_getv(e, Acceleration3D).y);
    }
    zox_tst_check(!zox_has(e, Jump), "a stroke began a jump");
    zox_delete(e);
}

static void zox_tst_jump_no_time_check(ecs* world) {
    const double delta = zox_delta_time;
    zox_delta_time = 1.0 / 60;
    float speeds[2];
    for (byte stops = 0; stops < 2; stops++) {
        const entity e = zox_tst_jumper(world, 0);
        zox_setv(e, Jump, zox_jump_time);
        speeds[stops] = zox_tst_jump_step(world, e, 0);
        if (stops) {
            zox_delta_time = 0;
            zox_run(world, zox_id(jump_force_system));
            const float push = zox_getv(e, Acceleration3D).y;
            zox_tst_check(push == 0, "a frame of no time pushes by [%f]", push);
            zox_setv(e, Acceleration3D, float3_zero);
            zox_delta_time = 1.0 / 60;
        }
        speeds[stops] += zox_tst_jump_pushed(world, e, 0);
        zox_delete(e);
    }
    zox_tst_check(fabsf(speeds[0] - speeds[1]) < 0.001f, "it jumps at [%f], with a frame of no time in it at [%f]", speeds[0], speeds[1]);
    zox_delta_time = delta;
}
