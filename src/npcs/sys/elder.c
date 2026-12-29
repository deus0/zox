// A town's elder: one in each town, standing on its square, who a player that found the town talks to (quests)
//  - spawned as the chunk its square's ground is in spawns its npcs: the realm's Elder kind, from the town's seed, so it's
//    the same person each time it streams in and in every session
//  - the chunk links to it (ElderLink): gone (killed, streamed out) while the chunk's here, the chunk spawns its npcs
//    again, the ones still about aside, so a town is never without one for long
//  - one a ball has is someone's pal: its town finds another as it next streams in

// the ground of a town's middle, a block of this chunk's or the one on its top: 0 if it isn't in this chunk (the middle
//  elsewhere, or something solid over it in the chunk above)
static byte town_middle_ground(ecs* world, const VoxelNode* voxels, const VoxelNode* above, byte depth, int3 chunk_block,
    entity* town, int3* ground)
{
    const int length = octree_size(depth);
    const entity here = town_middle_in(world, (int2) { chunk_block.x, chunk_block.z }, length);
    if (!here) {
        return 0;
    }
    const int2 middle = zox_getv(here, BlockPosition2);
    const byte2 column = { middle.x - chunk_block.x, middle.y - chunk_block.z };
    for (int y = 0; above && y < length; y++) {
        if (getv_VoxelNode(above, depth, (byte3) { column.x, y, column.y })) {
            return 0;
        }
    }
    const byte y = find_position_on_ground(voxels, above, depth, column);
    if (y == 255) {
        return 0;
    }
    *town = here;
    *ground = (int3) { middle.x, chunk_block.y + y, middle.y };
    return 1;
}

// one who has a place of their own (an elder on its square, a merchant behind its counter): the same person each time, by the
//  seed, idling there till met. Its chunk's, and what it's linked by (ElderLink): 1 if it spawned
//  - at: the block it stands in, title: said before its name
static byte npc_spawn_placed(ecs* world, entity chunk, entity link, entity realm, entity terrain, entity type, const char* title,
    uint seed, int3 at, byte facing, float scale, byte distance, byte invisible)
{
    const float3 position = { (at.x + 0.5f) * scale, (at.y + 0.5f) * scale, (at.z + 0.5f) * scale };
    char given[64], name[64];
    snprintf(name, sizeof(name), "%.24s %.32s", title, generate_name(seed, given));
    const entity npc = spawn_character3_npc(world, type, realm, terrain, seed, distance, invisible, position,
        quaternion_from_euler((float3) { 0, facing * 90 * degreesToRadians, 0 }), name);
    if (!npc) {
        return 0;
    }
    movement_lock(world, npc, npc_spawn_movement_locks(world, npc));
    zox_link(world, chunk, ChunkCharacters, npc);
    zox_set_link_internal(world, chunk, link, npc);
    zox_setv(npc, HomePosition, position);
    zox_setv(npc, DefaultBehaviour, zox_behaviour_idle);
    npc_raise_levels(world, npc, type, 0, (int2) { at.x, at.z }, seed, 0);
    return 1;
}

// the elder of the town whose middle this chunk has, if it isn't here: 1 if it spawned
static byte npc_spawn_elder(ecs* world, entity chunk, entity realm, entity terrain, const VoxelNode* voxels,
    const VoxelNode* above, byte depth, int3 chunk_block, float scale, const entity* types, uint types_count,
    byte distance, byte invisible)
{
    entity type = 0, town;
    for (uint k = 0; k < types_count && !type; k++) {
        type = zox_has(types[k], Elder) ? types[k] : 0;
    }
    int3 at;
    if (!type || zox_valid(zox_get_link(world, chunk, ElderLink)) ||
        !town_middle_ground(world, voxels, above, depth, chunk_block, &town, &at)) {
        return 0;
    }
    // called by what it is too ("Elder Boney"): the one to look for
    return npc_spawn_placed(world, chunk, zox_id(ElderLink), realm, terrain, type, zox_getv(type, ZoxName), zox_getv(town, Seed), at, 0,
        scale, distance, invisible);
}
