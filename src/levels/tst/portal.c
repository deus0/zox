// tst: level_portal, a level's own portals: a pair is open once it's built, one with a signal only once its switch is on
//  - in two files of a level, as a way back home from its end is
//  - run: bash bsh/tst.sh level_portal
static entity zox_tst_level_doors;
static int zox_tst_level_portal_frames;

// how many portals of a pair are open, each to its other
static int zox_tst_level_portals_open(ecs* world, byte pair) {
    int open = 0;
    zox_each_begin(LevelPair);
        const entity other = zox_get_link(world, e, PortalLink);
        open += zox_getv(e, LevelPair) == pair && zox_valid(other) && zox_getv(other, LevelPair) == pair && zox_get_link(world, other, PortalLink) == e;
    zox_each_end();
    return open;
}

static byte zox_tst_level_portal_ready(ecs* world) {
    const int frame = zox_tst_level_portal_frames++;
    zox_tst_waiting = "the level's portals";
    if (!frame) {
        zox_tst_check(zox_tst_level_graph(world, "tst_far", "level tst_far\nplace at=0,0,0\nportal at=0,0,3 turn=180 pair=2 signal=1\nswitch at=0,0,0 by=crate stays=yes\n"),
            "the far room's file isn't read");
        zox_tst_check(zox_tst_level_graph(world, "tst_doors", "level tst_doors\nroom at=0,0,0 size=8,4,8\nportal at=-2,0,-3.9\nportal at=2,0,-3.9\n"
            "portal at=0,0,-3.9 pair=2\ngraph file=tst_far at=0,0,20\n"), "the level's file isn't read");
        zox_tst_level_doors = spawn_level(world, 0, "tst_doors", 0);
        return 0;
    }
    if (!zox_has(zox_tst_level_doors, LevelBuilt)) {
        zox_tst_level_portal_frames = 1;
        return 0;
    }
    if (frame == 4) {
        zox_tst_check(zox_tst_level_portals_open(world, 1) == 2, "a pair with no signal isn't open");
        zox_tst_check(!zox_tst_level_portals_open(world, 2), "a pair is open before its switch is on");
        zox_each_begin(LevelSwitch);
            const float3 at = zox_getv(e, LevelRest);
            const entity crate = spawn_lit_box(world, zox_tst_level_doors, at, float3_single(0.4f), quaternion_identity, color_white);
            loose_body_add(world, crate, (float3) { at.x, at.y + 0.2f, at.z }, float3_single(0.2f), 6);
            zox_setv(crate, Grounded, ground_state_grounded);
        zox_each_end();
    }
    return frame > 4 && zox_tst_level_portals_open(world, 2) == 2;
}

static void zox_tst_level_portal_check(ecs* world) {
    zox_tst_check(zox_tst_level_portals_open(world, 2) == 2, "the switch is on and its pair isn't open");
    zox_each_begin(LevelPair);
        const float3 at = zox_getv(e, Position3D), out = float4_rotate_float3(zox_getv(e, Rotation3D), (float3) { 0, 0, 1 });
        zox_tst_check(fabsf(at.y - 1) < 0.01f, "a portal's middle is [%f] up", at.y);
        zox_tst_check(at.z > 10 ? out.z < -0.99f && fabsf(at.z - 23) < 0.05f : out.z > 0.99f, "a portal at [%f] faces [%f]", at.z, out.z);
    zox_each_end();
    zox_delete(zox_tst_level_doors);
}
