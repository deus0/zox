#include "expand.c"
#include "spawn.c"
#include "chunks.c"
#include "chests.c"
#include "in_dungeon.c"
#include "map_marker.c"

void zox_systems_dungeons(ecs* world) {
    // Spawns new blocks
    // it adds to a chunk's VoxelNodeQueue, locked from other cores, in a phase where nothing else walks or adds to one: voxel_update_queue_system
    //  walks it in zoxp_update, chunk_edits_collect_system in zoxp_contacts
    zox_system(
        dungeon_block_system,
        zoxp_follow,
        [in] timing.TimerState,
        [in] DungeonWallType,
        [none] blocks.BlockDungeon
    );
    // A region has many dungeons, each spawned with its layout (main thread: it spawns them)
    zox_system_1(
        dungeons_spawn_system,
        zoxp_spawn,
        [in] core.Seed,
        [in] blocks.BlockPosition2,
        [in] blocks.BlockSize2,
        [out] core.GenerateCounter,
        [none] regions.Region,
        [none] dungeons.GenerateDungeons,
        [none] !towns.GenerateTowns     // apart from its towns (and mountains, placed before them)
    );
    // Carves them into chunks as they generate, after towns (towns/sys/walls.c), before their light
    zox_system(
        dungeon_chunk_system,
        zoxp_update,
        [in] chunks.NodeDepth,
        [in] chunks3.ChunkPosition,
        [out] core.GenerateCounter,
        [out] chunks3.VoxelNode,
        [out] ?chunks3.ChunkBlocks,
        [out] ?chunks3.BlockDatas,
        [none] voxel_terrains.TerrainChunk,
        [none] dungeons.GenerateDungeons,
        [none] !towns.GenerateTowns
    );
    // a chest's loot is its dungeon's, once its region is done
    zox_system(
        dungeon_chest_system,
        zoxp_update,
        [in] blocks.VoxelLocalPosition,
        [none] dungeons.GenerateDungeons,
        [none] chests.ChestOpen
    );
    zox_filter(dungeons, [in] dungeons.DungeonBoundsMin, [in] dungeons.DungeonBoundsMax, [none] dungeons.Dungeon);
    zox_system_ctx(
        in_dungeon_system,
        zoxp_update,
        dungeons,
        [in] transforms3.Position3D,
        [none] players.PlayerCharacter
    );
    zox_filter(places, [in] blocks.BlockPosition2, [none] dungeons.Dungeon);
    zox_system_ctx_1(
        map_dungeon_marker_system,
        zoxp_spawn,
        places,
        [in] layouts.LayoutSize,
        [in] rendering.TextureSize,
        [none] maps.MapView
    );
}
