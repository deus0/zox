#include "stand.c"

static void zox_systems_tile_scenery(ecs* world) {
    zox_system_1(
        scenery2_stand_system,
        zoxp_spawn,
        [in] chunks2.TileNode,
        [in] chunks2.Chunk2Position,
        [in] transforms.Scale1(up ChildOf),     // its terrain's
        [in] core.Seed(up ChildOf),             // its realm's
        [none] tile_scenery.GenerateScenery2,
        [none] chunks2.Chunk2
    );
}
