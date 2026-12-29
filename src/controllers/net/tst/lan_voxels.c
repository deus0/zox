// tst: network_lan_voxels, a block built on one machine is on all the others (three programs, src/networking/tst/machines.c)
//  - each program has one bare chunk of air in a realm of its own, and is in the host's room
//  - each places a block at a place of its own, as a player does: everyone's terrain has all three, theirs and the others'
//  - run: bash bsh/tst.sh network_lan_voxels
static entity zox_tst_lan_voxels_terrain = 0;
static entity zox_tst_lan_voxels_player = 0;
static entity zox_tst_lan_voxels_link = 0;
static entity zox_tst_lan_voxels_character = 0;    // what stands for it in the room, a bare entity
static byte zox_tst_lan_voxels_placed = 0;
static byte zox_tst_lan_voxels_value = 0;

static int3 zox_tst_lan_voxels_block(byte machine) {
    return (int3) { 4 + machine, 4, 4 };
}

// how many of the programs' blocks this one's terrain has
static uint zox_tst_lan_voxels_there(ecs* world) {
    uint there = 0;
    for (uint i = 0; i <= zox_tst_clients(); i++) {
        there += terrain_voxel_at(world, zox_tst_lan_voxels_terrain, zox_tst_lan_voxels_block(i)) == zox_tst_lan_voxels_value;
    }
    return there;
}

byte zox_tst_network_lan_voxels_ready(ecs* world) {
    if (!zox_tst_lan_voxels_terrain) {
        zox_tst_waiting = "a bare realm and terrain";
        const entity terrain = zox_tst_world_ready(world);
        if (!zox_valid(terrain)) {
            return 0;
        }
        const entity realm = zox_get_parent(world, terrain);
        zox_tst_lan_voxels_value = zox_getv(zox_get(realm, BlockLinks)->value[0], BlockIndex);
        spawn_chunk3_parent_chunk(world, prefab_chunk_lit, terrain, int3_zero, zox_getv(terrain, NodeDepth));
        zox_tst_lan_voxels_player = zox_new();
        zox_tst_lan_voxels_character = zox_new();
        zox_setv(zox_tst_lan_voxels_character, Position3D, float3_zero);
        zox_setv(zox_tst_lan_voxels_character, Rotation3D, float4_identity);
        zox_tst_lan_voxels_terrain = terrain;
        return 0;
    }
    const entity terrain = zox_tst_lan_voxels_terrain;
    if (!zox_tst_lan_voxels_link) {
        const entity link = zox_tst_room_ready(world, zox_tst_lan_voxels_player, zox_tst_lan_voxels_character);
        if (!link) {
            return 0;
        }
        zox_set_parent(world, link, zox_get_parent(world, terrain));    // a realm's room, as a game's is
        zox_tst_lan_voxels_link = link;
        return 0;
    }
    zox_tst_waiting = "every machine's room to be in its realm";
    if (!zox_tst_lan_voxels_placed) {
        byte3 local;
        const entity chunk = terrain_chunk_local(world, terrain, zox_tst_lan_voxels_block(zox_tst_machine()), &local);
        if (!zox_valid(chunk) || !zox_has(chunk, VoxelNodeQueue) || !zox_tst_meet("in its realm")) {
            return 0;
        }
        a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .position = local,
            .value = zox_tst_lan_voxels_value, .origin = zox_voxel_origin_player });
        zox_tst_lan_voxels_placed = 1;
        return 0;
    }
    zox_tst_waiting = "every machine's block in this one's terrain";
    return zox_tst_lan_voxels_there(world) == zox_tst_clients() + 1 && zox_tst_meet("built");
}

void zox_tst_network_lan_voxels_check(ecs* world) {
    const uint there = zox_tst_lan_voxels_there(world);
    zox_tst_check(there == zox_tst_clients() + 1, "its terrain has [%u] of [%u] blocks", there, zox_tst_clients() + 1);
}
