// tst: senses_who, who's seen and heard (sys/notice.c, sys/sensed.c)
//  - someone who sees 10m ahead of them and hears 8m, one other each, a hundred metres apart. No bodies, only the wall block
//  - seen ahead, not past the wall, behind, or far in the dark; behind too by who sees all round, or right beside them
//  - heard past the wall while they run, not standing
//  - run: bash bsh/tst.sh senses_who --module senses
typedef struct {
    const char* name;
    float ahead, cone, speed, dark, night;     // how far ahead the other is, under 0 behind
    byte wall, seen, heard;
} zox_tst_senses_case;
static const zox_tst_senses_case zox_tst_senses_cases[] = {
    { "ahead", .ahead = 5, .cone = 0.5f, .seen = 1 },
    { "past the wall", .ahead = 5, .cone = 0.5f, .wall = 1 },
    { "running past the wall", .ahead = 5, .cone = 0.5f, .wall = 1, .speed = 10, .heard = 1 },
    { "behind", .ahead = -5, .cone = 0.5f },
    { "behind, who sees all round", .ahead = -5, .cone = -1, .seen = 1 },
    { "right behind", .ahead = -1.5f, .cone = 0.5f, .seen = 1 },
    { "too far", .ahead = 11, .cone = 0.5f },
    { "far in the dark", .ahead = 5, .cone = 0.5f, .dark = 1 },
    { "near in the dark", .ahead = 2.5f, .cone = 0.5f, .dark = 1, .seen = 1 },
    { "far at midnight", .ahead = 5, .cone = 0.5f, .night = 1 },
    { "running too far to hear", .ahead = -9, .cone = 0.5f, .speed = 10 },
};
#define zox_tst_senses_count (sizeof(zox_tst_senses_cases) / sizeof(*zox_tst_senses_cases))

static entity zox_tst_senser(ecs* world, entity terrain, float3 position, float cone) {
    const entity e = zox_new();
    zox_setv(e, Position3D, position);
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, Bounds3D, float3_zero);
    zox_set_link(world, e, TerrainLink, terrain);
    senses_add(world, e, 10, cone, 8);
    return e;
}

static entity zox_tst_sensed_one(ecs* world, float3 position, float speed, float light) {
    const entity e = zox_new();
    zox_setv(e, Position3D, position);
    zox_setv(e, Velocity3D, ((float3) { speed, 0, 0 }));
    zox_setv(e, Brightness, light);
    zox_setv(e, BlockBrightness, 0);
    zox_add(e, Character);
    return e;
}

// what one has sensed of another, 0 nothing
static entity zox_tst_sensed_of(ecs* world, entity by, entity of) {
    zox_each_linked(world, SensedLink, of, e) {
        if (zox_is_linked(world, e, SenserLink, by)) {
            zox_children_end(linked_it_e);
            return e;
        }
    }
    return 0;
}

static void zox_tst_senses_run(ecs* world) {
    zox_run(world, zox_id(sense_notice_system));
    zox_run(world, zox_id(sensed_system));
}

static void zox_tst_senses_who_check(ecs* world) {
    const float3 forward = quaternion_to_normal(quaternion_identity);
    const entity terrain = zox_tst_wall_terrain(world);
    entity by[zox_tst_senses_count], of[zox_tst_senses_count];
    for (uint i = 0; i < zox_tst_senses_count; i++) {
        const zox_tst_senses_case c = zox_tst_senses_cases[i];
        // the wall's 2m ahead of who's by it, the others are far to its side
        const float3 at = float3_add((float3) { 0.5f + (c.wall ? 0 : 100 * (i + 1)), 0.5f, 0.5f }, float3_scale(forward, -2));
        by[i] = zox_tst_senser(world, terrain, at, c.cone);
        zox_setv(by[i], SkyTint, c.night ? sky_night_tint : float3_one);
        of[i] = zox_tst_sensed_one(world, float3_add(at, float3_scale(forward, c.ahead)), c.speed, c.dark ? 0 : 1);
    }
    zox_tst_senses_run(world);
    for (uint i = 0; i < zox_tst_senses_count; i++) {
        const zox_tst_senses_case c = zox_tst_senses_cases[i];
        const entity e = zox_tst_sensed_of(world, by[i], of[i]);
        const byte seen = e && zox_has(e, Seen), heard = e && zox_has(e, Heard);
        zox_tst_check(seen == c.seen, "%s: seen [%i]", c.name, seen);
        zox_tst_check(heard == c.heard, "%s: heard [%i]", c.name, heard);
        zox_tst_check((e != 0) == (c.seen || c.heard), "%s: known [%i]", c.name, e != 0);
    }
    for (uint i = 0; i < zox_tst_senses_count; i++) {
        zox_delete(by[i]);
        zox_delete(of[i]);
    }
}

// tst: sensed_lost, what's sensed is kept a while: one seen walks off nearer, then out of sight, then is gone
//  - its place and clearness go with them while seen; then it stays where they were last, still known once they're gone
//  - forgotten after sense_memory of their clock
//  - run: bash bsh/tst.sh sensed_lost --module senses
static void zox_tst_sensed_lost_check(ecs* world) {
    const float3 forward = quaternion_to_normal(quaternion_identity);
    const entity terrain = zox_tst_wall_terrain(world);
    const entity by = zox_tst_senser(world, terrain, float3_scale(forward, -50), 0.5f);
    zox_setv(by, ClockTime, 100);
    const float3 nearer = float3_scale(forward, -46);
    const entity of = zox_tst_sensed_one(world, float3_scale(forward, -42), 0, 1);
    zox_tst_senses_run(world);
    const entity e = zox_tst_sensed_of(world, by, of);
    zox_tst_check(e, "one ahead isn't known");
    if (!e) {
        return;
    }
    const float clarity = zox_getv(e, Clarity);
    zox_setv(of, Position3D, nearer);
    zox_tst_senses_run(world);
    zox_tst_check(zox_tst_sensed_of(world, by, of) == e && float3_equals(zox_getv(e, Position3D), nearer) && zox_getv(e, Clarity) > clarity,
        "nearer, it isn't known there and clearer [%.2f] than [%.2f]", zox_getv(e, Clarity), clarity);
    zox_setv(of, Position3D, float3_scale(forward, -80));
    zox_setv(by, ClockTime, 110);
    zox_tst_senses_run(world);
    zox_tst_check(!zox_has(e, Seen) && float3_equals(zox_getv(e, Position3D), nearer) && zox_getv(e, SeenAt) == 100,
        "out of sight, it's still seen or isn't where it was last");
    zox_delete(of);
    zox_tst_senses_run(world);
    zox_tst_check(zox_alive(e) && !zox_get_link(world, e, SensedLink), "its one gone, it isn't remembered");
    zox_setv(by, ClockTime, 100 + sense_memory + 1);
    zox_tst_senses_run(world);
    zox_tst_check(!zox_alive(e), "it's never forgotten");
    zox_delete(by);
}
