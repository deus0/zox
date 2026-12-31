// tst: level_door, a door in two halves that wears a build: shut they fill its doorway, with power each is in the wall at its side, and what's drawn
//  goes with it
//  - run: bash bsh/tst.sh level_door --module levels
static entity zox_tst_door_level;
static byte zox_tst_door_was_shut;

// its halves, the one to the west first: how many
static int zox_tst_door_halves(ecs* world, entity halves[2]) {
    int count = 0;
    zox_each_begin(LevelRise);
        if (count++ < 2) {
            halves[zox_getv(e, LevelRise).x > 0] = e;
        }
    zox_each_end();
    return count;
}

// where the middle of a half's slab is drawn, wherever it's turned: 0 nothing is
static byte zox_tst_door_drawn(ecs* world, entity half, float3* at) {
    const entity build = zox_get_child_by_id(world, half, zox_id(Build));
    const entity piece = build ? zox_get_child_by_id(world, build, zox_id(BuilderPiece)) : 0;
    const entity section = piece ? zox_get_child_by_id(world, piece, zox_id(BuilderSection)) : 0;
    if (!section) {
        return 0;
    }
    *at = float3_add(zox_getv(section, Position3D), float4_rotate_float3(zox_getv(section, Rotation3D), (float3) { -0.5f, 1, 0 }));
    return 1;
}

// is a half open, and what's drawn of it there with it
static byte zox_tst_door_open(ecs* world, entity half) {
    float3 drawn;
    return zox_getv(half, LevelPhase) == 1 && zox_tst_door_drawn(world, half, &drawn) && fabsf(drawn.x - zox_getv(half, Position3D).x) < 0.05f;
}

static byte zox_tst_level_door_ready(ecs* world) {
    zox_tst_step(1.0 / 60);
    if (!zox_tst_door_level) {
        zox_tst_check(zox_tst_level_graph(world, "tst_leaf", "build tst_leaf\nbox slab at=-0.5,0,0 size=1,2,0.1\ngenerate mesh leaf of=slab\nspawn mesh of=leaf solid=no\n") &&
            zox_tst_level_graph(world, "tst_doors", "level tst_doors\ndoor at=10,0,0 size=2,2,0.2 seconds=0.2 slide=1 look=tst_leaf\n"), "a file isn't read");
        zox_tst_door_level = spawn_level(world, 0, "tst_doors", 0);
        return 0;
    }
    zox_tst_waiting = "the door to be there, then open with what's drawn of it";
    entity halves[2] = { 0 };
    if (!zox_has(zox_tst_door_level, LevelBuilt) || zox_tst_door_halves(world, halves) != 2) {
        return 0;
    }
    if (!zox_tst_door_was_shut) {
        zox_tst_door_was_shut = 1;
        for (int i = 0; i < 2; i++) {
            const float3 at = zox_getv(halves[i], Position3D), half = zox_getv(halves[i], Bounds3D);
            zox_tst_check(fabsf(at.x - (i ? 10.5f : 9.5f)) < 0.01f && fabsf(half.x - 0.5f) < 0.01f && zox_has(halves[i], SolidBox), "half [%i] is at [%f], [%f] wide", i, at.x, half.x * 2);
            zox_add(halves[i], LevelPowered);
        }
        return 0;
    }
    return zox_tst_door_open(world, halves[0]) && zox_tst_door_open(world, halves[1]);
}

static void zox_tst_level_door_check(ecs* world) {
    entity halves[2] = { 0 };
    zox_tst_door_halves(world, halves);
    for (int i = 0; i < 2; i++) {
        const float at = zox_getv(halves[i], Position3D).x, to = i ? 11.5f : 8.5f;
        zox_tst_check(fabsf(at - to) < 0.01f, "half [%i] opens to [%f], not [%f]", i, at, to);
        float3 drawn = float3_zero;
        zox_tst_check(zox_tst_door_drawn(world, halves[i], &drawn), "half [%i] has nothing drawn", i);
        zox_tst_check(fabsf(drawn.x - to) < 0.05f && fabsf(drawn.y - 1) < 0.05f, "half [%i] is drawn at [%f %f]", i, drawn.x, drawn.y);
    }
    zox_delete(zox_tst_door_level);
}
