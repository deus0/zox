// tst: crowd_apart, bodies that stand push each other apart, softly (loose3/fun/crowd.c), at 30, 60 and 90 frames a second
//  - a light and a heavy one half in each other come apart, the light one further, no faster than eased; then they're still
//  - one walks into a light one and a heavy one: the light one's pushed further. Neither ends in the other
//  - one dropped on another's head stands on it or lies beside it, still
//  - a dead one isn't pushed
// tst: crowd_way, two walk at each other in a way one of them wide (walls held here), at 30, 60 and 90 frames a second
//  - the heavier walks the other out of it and gets where it goes, not through the other; so does a player against one
//    heavier, never walked back
//  - neither shakes: each turns back and on again a few times at most
//  - run: bash bsh/tst.sh crowd_apart, crowd_way
#define zox_tst_crowd_rates 3
static const float zox_tst_crowd_fps[zox_tst_crowd_rates] = { 30, 60, 90 };

static entity zox_tst_crowd_one(ecs* world, float x, float y, float z, float wide, float mass) {
    const entity e = zox_new();
    zox_tst_loose_stand(world, e, (float3) { x, y, z }, (float3) { wide, 0.5f, wide }, mass);
    return e;
}

static byte zox_tst_crowd_now(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_crowd_overlapped(ecs* world, int fps) {
    const entity e[2] = { zox_tst_crowd_one(world, 0, 0.5f, 0, 0.2f, 30), zox_tst_crowd_one(world, 0.2f, 0.5f, 0, 0.2f, 90) };
    float fastest = 0;
    float3 at[2] = { float3_zero, float3_zero };
    for (int f = 0; f < fps * 3; f++) {
        if (f == fps * 2) {
            at[0] = zox_getv(e[0], Position3D);
            at[1] = zox_getv(e[1], Position3D);
        }
        zox_tst_loose_run(world, NULL, 0, 0, 1.0 / fps);
        fastest = fmaxf(fastest, float3_length(zox_getv(e[0], Velocity3D)));
    }
    const float light = -zox_getv(e[0], Position3D).x, heavy = zox_getv(e[1], Position3D).x - 0.2f;
    const float drifts = float3_distance(at[0], zox_getv(e[0], Position3D)) + float3_distance(at[1], zox_getv(e[1], Position3D));
    zox_log("[tst] [metric] crowd_apart [%i]fps: the light one moved [%.3f], the heavy [%.3f], fastest [%.2f], then drifted [%.5f]", fps, light, heavy, fastest, drifts);
    zox_tst_check(light + heavy > 0.19f, "[%i]fps: they're [%.3f] in each other still", fps, 0.2f - light - heavy);
    zox_tst_check(light > heavy * 2, "[%i]fps: the heavy one gave way [%.3f], the light one [%.3f]", fps, heavy, light);
    zox_tst_check(fastest < 1.6f, "[%i]fps: flung apart at [%.2f]", fps, fastest);
    zox_tst_check(drifts < 0.002f, "[%i]fps: apart, they moved [%.5f] in a second", fps, drifts);
    zox_delete(e[0]);
    zox_delete(e[1]);
}

// how far one of a mass is pushed by one of 60kg walking into it for 2 seconds
static float zox_tst_crowd_pushed(ecs* world, int fps, float mass, byte dead) {
    const entity walks = zox_tst_crowd_one(world, 0, 0.5f, 0, 0.2f, 60), stands = zox_tst_crowd_one(world, 0, 0.5f, 0.6f, 0.2f, mass);
    if (dead) {
        zox_add(stands, Dead);
    }
    float in = 0;
    for (int f = 0; f < fps * 2; f++) {
        zox_tst_loose_walk(world, walks, (float3) { 0, 0, 1.3f }, 1.0f / fps);
        zox_tst_loose_run(world, NULL, 0, 0, 1.0 / fps);
        in = fmaxf(in, 0.4f - float3_distance(zox_getv(walks, Position3D), zox_getv(stands, Position3D)));
    }
    zox_tst_check(dead || in < 0.05f, "[%i]fps: one walked [%.3f] into one of [%.0f]kg", fps, in, mass);
    const float pushed = float3_distance(zox_getv(stands, Position3D), (float3) { 0, 0.5f, 0.6f });
    zox_delete(walks);
    zox_delete(stands);
    return pushed;
}

static void zox_tst_crowd_on_head(ecs* world, int fps) {
    const entity e[2] = { zox_tst_crowd_one(world, 0, 0.5f, 0, 0.2f, 60), zox_tst_crowd_one(world, 0.05f, 1.8f, 0, 0.2f, 60) };
    zox_setv(e[1], Grounded, ground_state_air);
    float fastest = 0;
    for (int f = 0; f < fps * 2; f++) {
        zox_tst_loose_run(world, e, 2, 1, 1.0 / fps);
        fastest = fmaxf(fastest, f > fps ? float3_length(zox_getv(e[1], Velocity3D)) : 0);
    }
    const float high = zox_getv(e[1], Position3D).y;
    const byte beside = physics3_flatten(float3_sub(zox_getv(e[0], Position3D), zox_getv(e[1], Position3D)), float3_up).x != 0 && high < 0.6f;
    zox_log("[tst] [metric] crowd_apart [%i]fps: on its head [%.3f] high, then its fastest [%.3f]", fps, high, fastest);
    zox_tst_check(beside || (high > 1.4f && high < 1.52f), "[%i]fps: dropped on its head it's [%.3f] high", fps, high);
    zox_tst_check(fastest < 0.05f, "[%i]fps: on its head it goes [%.3f]", fps, fastest);
    zox_delete(e[0]);
    zox_delete(e[1]);
}

static void zox_tst_crowd_apart_check(ecs* world) {
    for (byte r = 0; r < zox_tst_crowd_rates; r++) {
        const int fps = zox_tst_crowd_fps[r];
        zox_tst_crowd_overlapped(world, fps);
        const float light = zox_tst_crowd_pushed(world, fps, 30, 0), heavy = zox_tst_crowd_pushed(world, fps, 600, 0);
        zox_log("[tst] [metric] crowd_apart [%i]fps: walked into, 30kg moved [%.2f], 600kg [%.2f]", fps, light, heavy);
        zox_tst_check(light > 0.3f && light > heavy * 3, "[%i]fps: 30kg was pushed [%.2f], 600kg [%.2f]", fps, light, heavy);
        zox_tst_check(zox_tst_crowd_pushed(world, fps, 30, 1) == 0, "[%i]fps: a dead one was pushed", fps);
        zox_tst_crowd_on_head(world, fps);
    }
}

#define zox_tst_crowd_way_end 2.0f     // the way's walls go this far either side
static void zox_tst_crowd_meet(ecs* world, int fps, byte player) {
    const float wide = 0.35f, goal = 4;
    const entity e[2] = { zox_tst_crowd_one(world, 0, 0.5f, -1.5f, wide, 60), zox_tst_crowd_one(world, 0, 0.5f, 1.5f, wide, 70) };
    if (player) {
        zox_add(e[0], PlayerCharacter);
    }
    float back = 0, in = 0, most = -1.5f, went[2] = { 0, 0 };
    int turned[2] = { 0, 0 }, frames = 0;
    const byte first = !player;     // who has the way: the player, else the heavier
    byte there = 0;
    for (; frames < fps * 15 && !((there >> first) & 1); frames++) {
        for (byte i = 0; i < 2; i++) {
            const float3 at = zox_getv(e[i], Position3D);
            const float3 to = { -at.x, 0, (i ? -goal : goal) - at.z };
            there |= (i ? at.z < -goal + 0.5f : at.z > goal - 0.5f) << i;
            zox_tst_loose_walk(world, e[i], (there >> i) & 1 ? float3_zero : float3_scale(float3_normalize(to), 1.3f), 1.0f / fps);
        }
        const byte in_way[2] = { fabsf(zox_getv(e[0], Position3D).z) < zox_tst_crowd_way_end, fabsf(zox_getv(e[1], Position3D).z) < zox_tst_crowd_way_end };
        zox_tst_loose_run(world, NULL, 0, 0, 1.0 / fps);
        for (byte i = 0; i < 2; i++) {
            Position3D* at = zox_getm(e[i], Position3D);
            Velocity3D* velocity = zox_getm(e[i], Velocity3D);
            const float room = 0.5f - wide;
            if (fabsf(at->value.z) < zox_tst_crowd_way_end && fabsf(at->value.x) > room) {
                if (in_way[i]) {
                    at->value.x = at->value.x > 0 ? room : -room;
                    velocity->value.x = 0;
                } else {    // the wall's end, beside its mouth
                    at->value.z = at->value.z > 0 ? zox_tst_crowd_way_end : -zox_tst_crowd_way_end;
                    velocity->value.z = 0;
                }
            }
            if (fabsf(velocity->value.z) > 0.05f) {
                turned[i] += went[i] * velocity->value.z < 0;
                went[i] = velocity->value.z;
            }
        }
        in = fmaxf(in, wide * 2 - float3_distance(zox_getv(e[0], Position3D), zox_getv(e[1], Position3D)));
        const float z = zox_getv(e[0], Position3D).z;
        most = fmaxf(most, z);
        back = fmaxf(back, most - z);
    }
    zox_log("[tst] [metric] crowd_way [%i]fps player [%i]: through in [%.1f]s, in by [%.2f], went back [%.2f], turned [%i %i]", fps, player,
        (float) frames / fps, in, back, turned[0], turned[1]);
    zox_tst_check((there >> first) & 1, "[%i]fps player [%i]: stuck, at [%.2f] and [%.2f]", fps, player, zox_getv(e[0], Position3D).z, zox_getv(e[1], Position3D).z);
    zox_tst_check(in < 0.15f, "[%i]fps player [%i]: one went [%.2f] into the other", fps, player, in);
    zox_tst_check(!player || back < 0.05f, "[%i]fps: a player was walked back [%.2f]", fps, back);
    zox_tst_check(turned[0] <= 4 && turned[1] <= 4, "[%i]fps player [%i]: they shook, turned [%i] and [%i] times", fps, player, turned[0], turned[1]);
    zox_delete(e[0]);
    zox_delete(e[1]);
}

static void zox_tst_crowd_way_check(ecs* world) {
    for (byte r = 0; r < zox_tst_crowd_rates; r++) {
        zox_tst_crowd_meet(world, zox_tst_crowd_fps[r], 0);
        zox_tst_crowd_meet(world, zox_tst_crowd_fps[r], 1);
    }
}

static void zox_tsts_loose_crowd(void) {
    zox_tst_add("crowd_apart", zox_tst_crowd_now, zox_tst_crowd_apart_check, 10);
    zox_tst_set_setup("crowd_apart", NULL, 1);
    zox_tst_add("crowd_way", zox_tst_crowd_now, zox_tst_crowd_way_check, 10);
    zox_tst_set_setup("crowd_way", NULL, 1);
}
