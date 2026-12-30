// manual tests: a body that stands on its own feet (StandsOnFeet, sys/stand.c), balance_body.c's bare person on a flat floor
//  - stand_grip: two shoved alike, one on ice (its feet's FootGrip 0.15) and one on stone: the ice's planted feet slip from under it,
//    the stone's hold to a centimetre, and that one's stopped sooner
//  - stand_rates: what its feet press moves it alike at 60, 30 and 15 frames a second: shoved less than it steps for, it's as
//    far off and as quick at each fifth of a second
//  - stand_view: its standing place (stand_place), a headset's view is there: stood a minute it stays, shoved it goes to where it
//    stands next and never back, whatever its body sways
//  - run: bash bsh/tst.sh stand_grip, stand_rates, stand_view
#define zox_tst_stand_ice 0.15f
#define zox_tst_stand_shove 2.5f        // metres a second
#define zox_tst_stand_nudge 0.3f        // less than it steps for
#define zox_tst_stand_rates 3
#define zox_tst_stand_fifths 4

static float zox_tst_stand_slid[2], zox_tst_stand_went[2];
static float2 zox_tst_stand_moved[zox_tst_stand_rates][zox_tst_stand_fifths];     // metres off, metres a second
static float zox_tst_stand_crept, zox_tst_stand_way, zox_tst_stand_straight, zox_tst_stand_back, zox_tst_stand_swayed;

static void zox_tst_stand_begin(ecs* world, int count, double dt) {
    const int kinds[2] = { 0, 0 };
    zox_tst_balance_begin(world, kinds, count, dt);
    for (int i = 0; i < count; i++) {
        zox_add(zox_tst_balance[i].body.owner, StandsOnFeet);
    }
    for (int f = 0; f < zox_tst_loco_settle; f++) {
        zox_tst_balance_run(world, count, dt);
    }
    for (int i = 0; i < count; i++) {
        zox_tst_balance[i].slid = 0;
    }
}

static byte zox_tst_stand_grip_ready(ecs* world) {
    const double dt = 1.0 / 60;
    zox_tst_stand_begin(world, 2, dt);
    float3 from[2];
    for (int i = 0; i < 2; i++) {
        const zox_tst_balance_body* b = &zox_tst_balance[i];
        from[i] = zox_getv(b->body.owner, Position3D);
        for (byte k = 0; k < zox_tst_loco_kinds[b->kind].legs; k++) {
            zox_setv(b->body.legs[k].thigh, FootGrip, i ? zox_tst_stand_ice : 1);
        }
        zox_tst_balance_kick(world, b, (float3) { zox_tst_stand_shove, 0, 0 }, dt);
    }
    for (int f = 0; f < 30; f++) {
        zox_tst_balance_run(world, 2, dt);
    }
    for (int i = 0; i < 2; i++) {
        zox_tst_stand_slid[i] = zox_tst_balance[i].slid;
        zox_tst_stand_went[i] = float3_distance(physics3_flatten(from[i], float3_up), physics3_flatten(zox_getv(zox_tst_balance[i].body.owner, Position3D), float3_up));
    }
    zox_tst_balance_end(world, 2);
    return 1;
}

static void zox_tst_stand_grip_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] stand_grip: shoved at [%.1f] metres a second, planted feet slid [%.1f]mm on stone, [%.1f]mm on ice, it went [%.2f]m and [%.2f]m",
        zox_tst_stand_shove, zox_tst_stand_slid[0] * 1000, zox_tst_stand_slid[1] * 1000, zox_tst_stand_went[0], zox_tst_stand_went[1]);
    zox_tst_check(zox_tst_stand_slid[0] < 0.01f, "its feet slid [%f]m on stone", zox_tst_stand_slid[0]);
    zox_tst_check(zox_tst_stand_slid[1] > 0.05f, "its feet held on ice, [%f]m", zox_tst_stand_slid[1]);
    zox_tst_check(zox_tst_stand_went[1] > zox_tst_stand_went[0] * 1.2f, "on ice it went [%f]m, on stone [%f]m", zox_tst_stand_went[1], zox_tst_stand_went[0]);
}

static byte zox_tst_stand_rates_ready(ecs* world) {
    const int rates[zox_tst_stand_rates] = { 60, 30, 15 };
    for (int r = 0; r < zox_tst_stand_rates; r++) {
        const double dt = 1.0 / rates[r];
        zox_tst_stand_begin(world, 1, dt);
        const entity owner = zox_tst_balance[0].body.owner;
        const float3 from = zox_getv(owner, Position3D);
        zox_tst_balance_kick(world, &zox_tst_balance[0], (float3) { zox_tst_stand_nudge, 0, 0 }, dt);
        for (int q = 0; q < zox_tst_stand_fifths; q++) {
            for (int f = 0; f < rates[r] / 5; f++) {
                zox_tst_balance_run(world, 1, dt);
            }
            zox_tst_stand_moved[r][q] = (float2) { zox_getv(owner, Position3D).x - from.x, zox_getv(owner, Velocity3D).x };
        }
        zox_tst_balance_end(world, 1);
    }
    return 1;
}

static void zox_tst_stand_rates_check(ecs* world) {
    (void) world;
    for (int q = 0; q < zox_tst_stand_fifths; q++) {
        const float2* m[zox_tst_stand_rates] = { &zox_tst_stand_moved[0][q], &zox_tst_stand_moved[1][q], &zox_tst_stand_moved[2][q] };
        zox_log("[tst] [metric] stand_rates: [%.1f]s after, at 60, 30 and 15 a second: [%.1f] [%.1f] [%.1f]mm off, at [%.3f] [%.3f] [%.3f] metres a second",
            (q + 1) * 0.2f, m[0]->x * 1000, m[1]->x * 1000, m[2]->x * 1000, m[0]->y, m[1]->y, m[2]->y);
        for (int r = 1; r < zox_tst_stand_rates; r++) {
            zox_tst_check(fabsf(m[r]->x - m[0]->x) < 0.02f, "it's [%f]m off at rate [%i], [%f]m at 60", m[r]->x, r, m[0]->x);
            // (then its feet step home, on another frame at each)
            zox_tst_check(q > 1 || fabsf(m[r]->y - m[0]->y) < 0.02f, "it goes at [%f] at rate [%i], [%f] at 60", m[r]->y, r, m[0]->y);
        }
    }
}

static byte zox_tst_stand_view_ready(ecs* world) {
    const double dt = 1.0 / 60;
    zox_tst_stand_begin(world, 1, dt);
    const entity owner = zox_tst_balance[0].body.owner;
    const float3 first = stand_place(world, owner);
    zox_tst_stand_crept = zox_tst_stand_way = zox_tst_stand_back = zox_tst_stand_swayed = 0;
    for (int f = 0; f < 60 * 60; f++) {
        zox_tst_balance_run(world, 1, dt);
        zox_tst_stand_crept = fmaxf(zox_tst_stand_crept, float3_distance(stand_place(world, owner), first));
    }
    const float3 from = stand_place(world, owner);
    float3 last = from;
    zox_tst_balance_kick(world, &zox_tst_balance[0], (float3) { 3, 0, 0 }, dt);
    float furthest = 0;
    for (int f = 0; f < 60 * 4; f++) {
        zox_tst_balance_run(world, 1, dt);
        const float3 now = stand_place(world, owner);
        zox_tst_stand_way += float3_distance(now, last);
        furthest = fmaxf(furthest, now.x);
        zox_tst_stand_back = fmaxf(zox_tst_stand_back, furthest - now.x);
        zox_tst_stand_swayed = fmaxf(zox_tst_stand_swayed, float3_distance(now, zox_getv(owner, Position3D)));
        last = now;
    }
    zox_tst_stand_straight = float3_distance(last, from);
    zox_tst_balance_end(world, 1);
    return 1;
}

static void zox_tst_stand_view_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] stand_view: stood a minute it crept [%.2f]mm, shoved at 3 it went [%.3f]m to a place [%.3f]m off, [%.1f]mm back at most, its body as far as [%.2f]m from it",
        zox_tst_stand_crept * 1000, zox_tst_stand_way, zox_tst_stand_straight, zox_tst_stand_back * 1000, zox_tst_stand_swayed);
    zox_tst_check(zox_tst_stand_crept < 0.001f, "stood still its place crept [%f]m", zox_tst_stand_crept);
    zox_tst_check(zox_tst_stand_straight > 0.1f, "shoved it went nowhere [%f]", zox_tst_stand_straight);
    zox_tst_check(zox_tst_stand_way < zox_tst_stand_straight * 1.05f, "it went [%f]m to a place [%f]m off", zox_tst_stand_way, zox_tst_stand_straight);
    zox_tst_check(zox_tst_stand_swayed > 0.03f, "its body never swayed off it [%f], nothing to keep a view off", zox_tst_stand_swayed);
}

void zox_tsts_stand(void) {
    zox_tst_add("stand_grip", zox_tst_stand_grip_ready, zox_tst_stand_grip_check, 10);
    zox_tst_add("stand_rates", zox_tst_stand_rates_ready, zox_tst_stand_rates_check, 10);
    zox_tst_add("stand_view", zox_tst_stand_view_ready, zox_tst_stand_view_check, 20);
    const char* names[] = { "stand_grip", "stand_rates", "stand_view" };
    for (byte i = 0; i < 3; i++) {
        zox_tst_set_manual(names[i]);
        zox_tst_set_setup(names[i], NULL, 1);
    }
}
