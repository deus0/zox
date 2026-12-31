// manual test: balance_rises, a fallen body up by its hands, knees and feet (handling/sys/rise.c)
//  - balance_body.c's bodies on bare floor, knocked onto its back, its front and its side, one with legs as long as half of it and one
//    without arms, one that's a capsule to its world: its middle stays as high as it stands, so it's let down
//    onto its hands and knees first and has less time on them; at 60 and 30 frames a second
//  - up on its feet in its time, not in a moment; its palms and a knee held it up off the ground before its feet alone did; its hips
//    never shot up; no hand, knee or foot in the ground while it's at it
//  - capsule_rises, a capsule body as games have it (ins/capsule_body.c), its legs short: knocked over any way it's up again, however it had to
//  - run: bash bsh/tst.sh balance_rises
#define zox_tst_rises_ways 6
#define zox_tst_rises_shove 14.0f       // metres a second: over it goes
#define zox_tst_rises_on 0.07f          // metres over the ground a palm's or a knee's bone is, on it
#define zox_tst_rises_in 0.035f         // metres into it a joint may be: a voxel, a wrist bends no further
static const char* zox_tst_rises_names[zox_tst_rises_ways] = { "back", "front", "side", "long legs", "no arms", "capsule" };
typedef struct {
    byte lay, up;
    float took;         // seconds from where it lay till it stood
    float pressed;      // seconds its hands and a knee had it, its hips off the ground
    float fastest;      // metres a second its hips went up
    float in;           // metres a hand, knee or ankle went into the ground
    float hips;
} zox_tst_rises_seen;
static zox_tst_rises_seen zox_tst_rises[2][zox_tst_rises_ways];

static void zox_tst_rises_look(ecs* world, const zox_tst_balance_body* b, zox_tst_rises_seen* seen, float dt) {
    const byte state = zox_tst_balance_of(world, b)->state;
    seen->lay |= state == balance_down;
    seen->up |= seen->lay && state >= balance_turning;
    seen->up |= seen->lay && state == balance_steady;
    const float hips = zox_getv(b->body.legs[0].thigh, Position3D).y;
    if (seen->lay && !seen->up && state > balance_down) {
        byte hands = 0, knees = 0;
        float low = 1;
        for (byte i = 0; i < 2; i++) {
            const float knee = zox_getv(b->body.legs[i].calf, Position3D).y;
            knees += knee < zox_tst_rises_on;
            low = fminf(low, fminf(knee, zox_getv(b->body.legs[i].foot, Position3D).y));
            if (b->hands[i]) {
                const float hand = zox_getv(b->hands[i], Position3D).y;
                hands += hand < zox_tst_rises_on;
                low = fminf(low, hand);
            }
        }
        seen->took += dt;
        seen->pressed += knees && (hands == 2 || !b->hands[0]) && hips > b->leg * 0.4f ? dt : 0;
        seen->fastest = fmaxf(seen->fastest, (hips - seen->hips) / dt);
        seen->in = fmaxf(seen->in, -low);
    }
    seen->hips = hips;
}

static void zox_tst_rises_run(ecs* world, zox_tst_rises_seen* seen, float dt) {
    const int kinds[zox_tst_rises_ways] = { 0, 0, 0, 2, 0, 0 };
    const float3 ways[zox_tst_rises_ways] = { { 0, 0, -1 }, { 0, 0, 1 }, { 1, 0, 0 }, { 0, 0, -1 }, { 0, 0, -1 }, { 0, 0, -1 } };
    for (int i = 0; i < zox_tst_rises_ways; i++) {
        zox_tst_balance_arm_count = i == 4 ? 0 : 2;
        zox_tst_balance_capsule = i == 5;
        zox_tst_balance_begin(world, &kinds[i], 1, dt);
        const zox_tst_balance_body* b = &zox_tst_balance[0];
        zox_tst_balance_kick(world, b, float3_scale(ways[i], zox_tst_rises_shove), dt);
        for (int f = 0; f < 8 / dt && !(seen[i].up && zox_tst_balance_of(world, b)->state == balance_steady); f++) {
            zox_tst_balance_run(world, 1, dt);
            zox_tst_rises_look(world, b, &seen[i], dt);
        }
        zox_tst_balance_end(world, 1);
    }
    zox_tst_balance_arm_count = 2;
    zox_tst_balance_capsule = 0;
}

static byte zox_tst_rises_ready(ecs* world) {
    memset(zox_tst_rises, 0, sizeof(zox_tst_rises));
    zox_tst_balance_floored = 1;
    zox_tst_rises_run(world, zox_tst_rises[0], 1.0f / 60);
    zox_tst_rises_run(world, zox_tst_rises[1], 1.0f / 30);
    zox_tst_balance_floored = 0;
    return 1;
}

static void zox_tst_rises_check(ecs* world) {
    (void) world;
    for (byte k = 0; k < 2; k++) {
        for (int i = 0; i < zox_tst_rises_ways; i++) {
            const zox_tst_rises_seen* seen = &zox_tst_rises[k][i];
            const char* name = zox_tst_rises_names[i];
            const int fps = k ? 30 : 60;
            zox_log("[tst] balance_rises: [%s] at [%i], up in [%.2f] s, [%.2f] of it on its hands and a knee, its hips [%.2f] m/s at most, [%.3f] in the ground", name, fps,
                seen->took, seen->pressed, seen->fastest, seen->in);
            zox_tst_check(seen->lay && seen->up, "[%s] at [%i], it never lay down [%i] or never got up [%i]", name, fps, seen->lay, seen->up);
            zox_tst_check(seen->took > 1 && seen->took < 2.6f, "[%s] at [%i] it took [%.2f] seconds to get up", name, fps, seen->took);
            zox_tst_check(seen->pressed > (i == 5 ? 0.15f : 0.2f), "[%s] at [%i], its hands and a knee had it only [%.2f] seconds", name, fps, seen->pressed);
            zox_tst_check(seen->fastest < 2, "[%s] at [%i], its hips shot up at [%.2f] m/s", name, fps, seen->fastest);
            zox_tst_check(seen->in < zox_tst_rises_in, "[%s] at [%i], a limb went [%.3f] into the ground", name, fps, seen->in);
        }
    }
}

#define zox_tst_capsule_rises_ways 8
#define zox_tst_capsule_rises_most 8.0f     // seconds from the shove, a try by its limbs that fails in it
static float zox_tst_capsule_rises[2][zox_tst_capsule_rises_ways];      // seconds till it stood, 0 it didn't
static byte zox_tst_capsule_rises_lay[2][zox_tst_capsule_rises_ways], zox_tst_capsule_rises_failed[2][zox_tst_capsule_rises_ways];

static byte zox_tst_capsule_rises_ready(ecs* world) {
    for (byte k = 0; k < 2; k++) {
        const float dt = k ? 1.0f / 30 : 1.0f / 60;
        for (int i = 0; i < zox_tst_capsule_rises_ways; i++) {
            zox_tst_balance_body* b = &zox_tst_balance[0];
            memset(b, 0, sizeof(*b));
            b->kind = zox_tst_loco_no_legs;     // (the fixture looks at no feet)
            const entity e = b->body.owner = zox_new();
            zox_tst_loose_stand(world, e, (float3) { 0, 0.6f, 0 }, (float3) { 0.3f, 0.6f, 0.15f }, 30);
            spawn_capsule_collider(world, e, 0.3f, 1.2f, float3_zero);
            zox_defer_begin();
            b->body.skeleton = spawn_capsule_body(world, e, 1.2f, 30, (color_rgb) { 235, 130, 70 }, 0);
            zox_defer_end();
            zox_tst_balance_arm_count = 0;
            for (int f = 0; f < 0.5f / dt; f++) {
                zox_tst_balance_run(world, 1, dt);
            }
            const float way = i * 2 * (float) M_PI / zox_tst_capsule_rises_ways;
            zox_tst_balance_kick(world, b, (float3) { sinf(way) * zox_tst_rises_shove, 0, cosf(way) * zox_tst_rises_shove }, dt);
            zox_tst_capsule_rises[k][i] = zox_tst_capsule_rises_lay[k][i] = zox_tst_capsule_rises_failed[k][i] = 0;
            for (int f = 0; f < 12 / dt && !zox_tst_capsule_rises[k][i]; f++) {
                zox_tst_balance_run(world, 1, dt);
                const body_balance* balance = zox_tst_balance_of(world, b);
                zox_tst_capsule_rises_lay[k][i] |= balance->state == balance_down;
                zox_tst_capsule_rises_failed[k][i] |= balance->failed;
                zox_tst_capsule_rises[k][i] = zox_tst_capsule_rises_lay[k][i] && balance->state == balance_steady ? f * dt : 0;
            }
            zox_tst_balance_arm_count = 2;
            zox_tst_balance_end(world, 1);
        }
    }
    return 1;
}

static void zox_tst_capsule_rises_check(ecs* world) {
    (void) world;
    for (byte k = 0; k < 2; k++) {
        for (int i = 0; i < zox_tst_capsule_rises_ways; i++) {
            const float took = zox_tst_capsule_rises[k][i];
            zox_log("[tst] capsule_rises: way [%i] at [%i], stood after [%.2f] s, failed by its limbs [%i]", i, k ? 30 : 60, took, zox_tst_capsule_rises_failed[k][i]);
            zox_tst_check(zox_tst_capsule_rises_lay[k][i] && took > 0, "way [%i] at [%i], it lay down [%i] and never stood again", i, k ? 30 : 60, zox_tst_capsule_rises_lay[k][i]);
            zox_tst_check(took < zox_tst_capsule_rises_most, "way [%i] at [%i], it stood only after [%.2f] seconds", i, k ? 30 : 60, took);
        }
    }
}

void zox_tsts_balance_rises(void) {
    zox_tst_add("capsule_rises", zox_tst_capsule_rises_ready, zox_tst_capsule_rises_check, 10);
    zox_tst_set_manual("capsule_rises");
    zox_tst_set_setup("capsule_rises", NULL, 1);
    zox_tst_add("balance_rises", zox_tst_rises_ready, zox_tst_rises_check, 10);
    zox_tst_set_manual("balance_rises");
    zox_tst_set_setup("balance_rises", NULL, 1);
}
