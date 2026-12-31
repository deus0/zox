#include "collision.c"
#include "linking.c"
#include "stream.c"
#include "inside.c"

static void zox_systems_tile_terrains(ecs* world) {
    // after physics2 moved the bodies (imported before)
    zox_system(
        tile_collision_system,
        zoxp_physics,
        [in] core.Size2,
        [out] physics2.LastPosition2,
        [out] transforms2.Position2,
        [out] physics2.Velocity2D,
        [out] physics.Grounded,
        [none] !colliders.NoClip
    );
    // where they ended up, what goes through tiles too
    zox_system(
        chunk2_link_system,
        zoxp_follow,
        [in] transforms2.Position2,
        [none] physics2.LastPosition2
    );
    // by the chunk it's linked to now
    zox_system(
        inside_block2_system,
        zoxp_follow,
        [in] transforms2.Position2,
        [out] blocks.InsideBlock,
        [out] blocks.InsideBlockPosition,
        [none] physics2.LastPosition2
    );
    zox_filter(streamers2, [in] transforms2.Position2, [in] streaming.StreamerFar);
    zox_system_ctx_1(
        chunk2_stream_system,
        zoxp_spawn,
        streamers2,
        [in] tile_terrains.Tile2Rule,
        [in] tile_terrains.Chunk2Rows,
        [in] transforms.Scale1,
        [in] core.Seed(up ChildOf),             // its realm's
        [none] chunks2.Chunk2Parent
    );
}
