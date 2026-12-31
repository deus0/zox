// tst: swim2, a 2D jumper in water, by its forces alone (characters/jump/sys/swim.c)
//  - it sinks slower than it's dropped, slowly at last; a stroke held raises it
//  - it leaps out with air over its tile, not from under water, nor while it still falls in fast
//  - run: bash bsh/tst.sh swim2
enum { zox_tst_swim2_water = 1 };

static byte zox_tst_swim2_at(lint seed, int2 tile) {
    (void) seed;
    return tile.y < 0 ? zox_tst_swim2_water : 0;
}

static float zox_tst_swim2_goes(ecs* world, entity e, float seconds, byte strokes) {
    const double previous_dt = zox_delta_time;
    zox_delta_time = 1.0 / 60.0;
    for (int i = 0; i < seconds * 60; i++) {
        if (strokes) {
            swim2_stroke(world, e);
        }
        zox_run(world, zox_id(gravity2d_system));
        zox_run(world, zox_id(swim2_system));
        zox_run(world, zox_id(acceleration2d_system));
    }
    zox_delta_time = previous_dt;
    return zox_getv(e, Velocity2D).y;
}

static void zox_tst_swim2_check(ecs* world) {
    const entity realm = zox_new();
    spawn_block2_liquid(world, realm, zox_tst_swim2_water, 1, "water", 0);
    const entity terrain = spawn_chunk2_parent(world, realm);
    zox_setv(terrain, Scale1, 1);
    spawn_chunks2(world, terrain, (int2) { 0, -1 }, int2_zero, 0, zox_tst_swim2_at);
    const entity e = zox_new();
    zox_setv(e, Velocity2D, ((float2) { 0, -10 }));
    zox_setv(e, Acceleration2D, float2_zero);
    zox_setv(e, Gravity2D, ((float2) { 0, -30 }));
    set_tile_body(world, e, terrain, (float2) { 1, -20 }, float2_single(0.5f));
    zox_add(e, InWater);
    const float sinks = zox_tst_swim2_goes(world, e, 2, 0);
    zox_tst_check(sinks < 0 && sinks > -2.5f, "it sinks [%f] a second", sinks);
    const float rises = zox_tst_swim2_goes(world, e, 2, 1);
    zox_tst_check(rises > 1, "with a stroke held it goes [%f] a second", rises);
    zox_setv(e, Velocity2D, float2_zero);
    zox_setv(e, InsideBlockPosition, ((int3) { 1, -5, 0 }));
    zox_tst_check(!swim2_at_surface(world, e), "it leaps out from under water");
    zox_setv(e, InsideBlockPosition, ((int3) { 1, -1, 0 }));
    zox_tst_check(swim2_at_surface(world, e), "at the surface it can't leap out");
    zox_setv(e, Velocity2D, ((float2) { 0, -10 }));
    zox_tst_check(!swim2_at_surface(world, e), "falling in fast it leaps out");
    zox_delete(e);
    zox_delete(realm);
}
