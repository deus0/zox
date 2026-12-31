#include "water.c"

static void zox_events_tile_terrains(ecs* world) {
    zox_on_add(inside_water2_event, [in] blocks.InsideBlock, [none] blocks.InsideBlockDirty, [none] physics2.LastPosition2);
    zox_on_add(water2_splash_event, [in] transforms2.Position2, [in] physics2.Velocity2D, [none] physics.InWater, [none] physics2.LastPosition2);
}
