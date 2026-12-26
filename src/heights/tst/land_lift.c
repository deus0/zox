// tst: land_lift, terrain_land_lift alone (heights/fun/land.c), no world: a LandMap's height lifted to blocks
//  - the sea's land (under terrain_land_open_sea) lifts under the surface, the highest land over it
//  - over 255 steps of land the lift never goes down
//  - a scale of twice (terrain_world_scale) lifts twice as far
//  - run: bash bsh/tst.sh land_lift
static byte zox_tst_land_lift_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_land_lift_check(ecs* world) {
    (void) world;
    int dry = 0, down = 0;
    for (int land = 0; land < 256; land++) {
        dry += land < terrain_land_open_sea && terrain_land_lift(land, 1) >= 0;
        down += land && terrain_land_lift(land, 1) < terrain_land_lift(land - 1, 1);
    }
    zox_tst_check(!dry, "[%i] of the sea's lands lift at or over the surface", dry);
    zox_tst_check(!down, "the lift went down [%i] times as the land went up", down);
    const float lift = terrain_land_lift(255, 1);
    zox_tst_check(lift > 0, "the highest land lifts [%f]", lift);
    zox_tst_check(terrain_land_lift(255, 2) == lift * 2, "a world twice as tall lifts [%f], not twice [%f]", terrain_land_lift(255, 2), lift);
}
