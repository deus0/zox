#include "load.c"

static void process_launch_voxel_terrains(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "voxel_terrains"), argv)) {
            process_arguments_terrain(world, argv, 3);
        }
    }
}

void zox_events_terrain(ecs *world) {
    zox_observer(terrain_chunk_initialized_event, EcsOnRemove, [none] voxel_terrains.TerrainChunk,
        [none] streaming.StreamedChunk, [none] core.Initialize);
    zox_on_add(game_state_terrain_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);
    zox_on_add(process_launch_voxel_terrains, [none] args.ArgInvoke);
}
