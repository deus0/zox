#define zox_voxel_queue_edit 0
#define zox_voxel_queue_post 1
#define zox_voxel_queue_end 2
// who made an edit: the game (water flowing, a dungeon, a door's other half: every machine makes it itself), a player
//  (shared with its room, chunks3/net), or its room (applied, not shared again, nothing dropped)
#define zox_voxel_origin_game 0
#define zox_voxel_origin_player 1
#define zox_voxel_origin_net 2
typedef struct {
    entity value;       // the block to be there, 0 air
    entity old_value;   // the one that was
    byte3 position;
    byte data;          // the voxel's block data (BlockDatas), 0 for none
    byte active;        // the voxel switched on (ActiveOctree: a door placed open), 0 for off
    byte old_data;      // its block data before, read after (a filler's offset to its base, multi_block_removed)
    byte old_active;    // if it was on before (its ActiveOctree), read after (a gravity cube dug out while on)
    byte state;
    byte flowed;        // set by flowing water (src/terrains/voxel/sys/water_flow.c): it doesn't start a flow of its own
    byte origin;        // zox_voxel_origin_*: a player's edits are shared with its room
    byte placer;        // who placed it (BlockPlacer: 1 + a player's index), after its data; 0 not kept
} VoxelNodeUpdate;

zoxc_queue(VoxelNodeQueue, VoxelNodeUpdate, 1);
zoxc_queue_remove_at(VoxelNodeQueue, VoxelNodeUpdate);
