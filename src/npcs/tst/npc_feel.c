// tst: npc_feel, npc_walks_by_stat, npc_turn, how an npc moves in numbers: its ai says where to (npc_move_system), the move
//  every character has walks and turns it (character3_move_system, doc/plans/movement.md)
//  - bare npcs on a ground with no terrain, only the systems that move one run on them, at 60 frames a second and at 10
//  - npc_feel: walking in peace and running to a fight or from one it's as fast as a player is, its time to 90% of that, and
//    it stops where it means to, sliding less than half of that closer
//  - npc_walks_by_stat: half the speed stat is half the speed, in peace and never in a fight (it walked at its prefab's)
//  - npc_turn: a quarter and a half turn end on its target, not swung past it (npcs swung 7 and 15 degrees past, at 10
//    frames a second everyone 31 and 63)
//  - run: bash bsh/tst.sh npc_feel
#define zox_tst_nf_ahead 4      // metres to the target it stops at
static const double zox_tst_nf_frames[] = { 1.0 / 60, 0.1 };

static entity zox_tst_nf_npc(ecs* world, float speed, byte behaviour, float3 target) {
    const entity e = zox_new();
    zox_add(e, Npc);
    zox_add(e, Frictioned);
    zox_add(e, NoClip);
    zox_setv(e, Behaviour, behaviour);
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, Velocity3D, float3_zero);
    zox_setv(e, Acceleration3D, float3_zero);
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, Omega3D, float3_zero);
    zox_setv(e, Alpha3D, float3_zero);
    zox_setv(e, Grounded, 1);
    zox_setv(e, CanJump, 0);
    zox_setv(e, JumpState, 0);
    zox_setv(e, TargetPosition, target);
    zox_setv(e, MoveToBuffer, default_npc_follow_distance);
    zox_setv(e, MoveDirection, float3_zero);
    zox_setv(e, FaceDirection, float3_zero);
    zox_setv(e, CharacterSpeed, 1);
    const entity stat = zox_new();
    zox_add(stat, StatSpeed);
    zox_setv(stat, StatValue, speed);
    zox_set_parent(world, stat, e);
    return e;
}

static void zox_tst_nf_step(ecs* world) {
    zox_run(world, zox_id(character_speed_system));
    zox_run(world, zox_id(npc_move_system));
    zox_run(world, zox_id(character3_move_system));
    zox_run(world, zox_id(friction3_system));
    zox_run(world, zox_id(spin3_damped_system));
}

// its top speed, 3 seconds on to a target far off, and the time to 90% of it
static float zox_tst_nf_top(ecs* world, float stat, byte behaviour, float* time) {
    const entity e = zox_tst_nf_npc(world, stat, behaviour, (float3) { 0, 0, 1000 });
    float speeds[180];
    const int count = 3 / zox_delta_time;
    for (int i = 0; i < count; i++) {
        zox_tst_nf_step(world);
        speeds[i] = float3_length(zox_getv(e, Velocity3D));
    }
    int reached = 0;
    while (speeds[reached] < speeds[count - 1] * 0.9f) {
        reached++;
    }
    *time = (reached + 1) * zox_delta_time;
    zox_delete(e);
    return speeds[count - 1];
}

static byte zox_tst_npc_feel_ready(ecs* world) {
    static const struct { const char* name; byte behaviour, runs; } ways[] = {
        { "wandering", zox_behaviour_wander, 0 }, { "fleeing", zox_behaviour_flee, 1 }, { "attacking", zox_behaviour_attack, 1 }
    };
    const double previous = zox_delta_time;
    for (int f = 0; f < 2; f++) {
        zox_delta_time = zox_tst_nf_frames[f];
        for (int i = 0; i < 3; i++) {
            float time;
            const float top = zox_tst_nf_top(world, 1, ways[i].behaviour, &time);
            const float player = max_velocity3D.y * (ways[i].runs ? run_speed : 1);
            const entity e = zox_tst_nf_npc(world, 1, ways[i].behaviour, (float3) { 0, 0, zox_tst_nf_ahead });
            float closest = zox_tst_nf_ahead;
            for (double t = 0; t < 8; t += zox_delta_time) {
                zox_tst_nf_step(world);
                closest = float_min(closest, zox_tst_nf_ahead - zox_getv(e, Position3D).z);
            }
            const float stopped = zox_tst_nf_ahead - zox_getv(e, Position3D).z;
            zox_delete(e);
            zox_log("[tst] [metric] npc_feel [%s] at [%.0f] fps: top speed [%.3f] m/s, to 90%% in [%.3f]s, stops [%.3f]m off its target",
                ways[i].name, 1 / zox_delta_time, top, time, stopped);
            zox_tst_check(fabsf(top - player) < player * 0.02f, "[%s] its top speed is [%.3f], a player's [%.3f]", ways[i].name, top, player);
            zox_tst_check(stopped < default_npc_follow_distance + 0.05f && closest > default_npc_follow_distance * 0.5f,
                "[%s] it stopped [%.3f] off its target, [%.3f] at its closest, not by [%.2f]", ways[i].name, stopped, closest, default_npc_follow_distance);
        }
    }
    zox_delta_time = previous;
    return 1;
}

static byte zox_tst_npc_walks_by_stat_ready(ecs* world) {
    const double previous = zox_delta_time;
    zox_delta_time = zox_tst_nf_frames[0];
    float time;
    const float half = zox_tst_nf_top(world, 0.5f, zox_behaviour_wander, &time), whole = zox_tst_nf_top(world, 1, zox_behaviour_wander, &time);
    zox_delta_time = previous;
    zox_tst_check(whole > 0.1f && fabsf(half / whole - 0.5f) < 0.02f, "with half the speed stat it walks at [%.3f], with a whole one [%.3f]", half, whole);
    return 1;
}

static byte zox_tst_npc_turn_ready(ecs* world) {
    const double previous = zox_delta_time;
    for (int f = 0; f < 2; f++) for (int degrees = 90; degrees <= 180; degrees += 90) {
        zox_delta_time = zox_tst_nf_frames[f];
        const float angle = (degrees - 1) * (M_PI / 180);       // a half turn's a degree short: one way round
        const entity e = zox_tst_nf_npc(world, 1, zox_behaviour_wander, (float3) { 1000 * sinf(angle), 0, 1000 * cosf(angle) });
        float turned = 0, last = 0, past = 0, off = 0;
        double settled = 0;
        for (double t = zox_delta_time; t < 4; t += zox_delta_time) {
            zox_tst_nf_step(world);
            const float yaw = quaternion_to_euler_y2(zox_getv(e, Rotation3D));
            turned += remainderf(yaw - last, 2 * M_PI);
            last = yaw;
            off = (turned - angle) * (180 / M_PI);
            past = float_max(past, off);
            settled = fabsf(off) > 3 ? t : settled;
        }
        zox_delete(e);
        zox_log("[tst] [metric] npc_turn [%i] degrees at [%.0f] fps: within 3 after [%.3f]s, [%.2f] past it at most", degrees, 1 / zox_delta_time, settled, past);
        zox_tst_check(past < 2, "turning [%i] it swung [%.1f] degrees past its target", degrees, past);
        zox_tst_check(fabsf(off) < 1 && settled < 1.5, "turning [%i] it's [%.1f] degrees off, within 3 after [%.2f]s", degrees, off, settled);
    }
    zox_delta_time = previous;
    return 1;
}

void zox_tsts_npc_feel(ecs* world) {
    (void) world;
    zox_tst_add("npc_feel", zox_tst_npc_feel_ready, NULL, 10);
    zox_tst_set_setup("npc_feel", NULL, 1);
    zox_tst_add("npc_walks_by_stat", zox_tst_npc_walks_by_stat_ready, NULL, 10);
    zox_tst_set_setup("npc_walks_by_stat", NULL, 1);
    zox_tst_add("npc_turn", zox_tst_npc_turn_ready, NULL, 10);
    zox_tst_set_setup("npc_turn", NULL, 1);
}
