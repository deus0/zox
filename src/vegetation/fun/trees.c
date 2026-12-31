// a tree's blocks in a chunk (BlockTree, a grown model): its lowest its base, the rest of its trunk the realm's filler up to
//  where it forks, each over the last and leading to it, leaning as its model does. Its crown is walked through: no blocks
//  - its model and turn come of its place, as the block vox its base spawns picks them (block_vox_model), so a chunk over
//    or under draws its own part, the same each time

// a tree's blocks, picked once a biome
typedef struct {
    entity models;      // its ModelGroup, or its one model
    ushort tree, trunk;  // their voxels, 0 it has none
    byte cube;          // blocks a side of its model
} GrownTree;

static GrownTree grown_tree_of(ecs* world, entity realm, entity biome) {
    const entity tree = biome_block(world, biome, zox_id(BlockTree));
    if (!tree) {
        return (GrownTree) { 0 };
    }
    return (GrownTree) { zox_get_link(world, tree, ModelLink), zox_getv(tree, BlockIndex), block_filler_voxel(world, realm, tree),
        block_cube_blocks(world, tree) };
}

// is one of its models not grown yet: where its trunk goes isn't known
static byte grown_tree_waits(ecs* world, const GrownTree* tree) {
    byte waits = !zox_valid(tree->models) || zox_has(tree->models, Generating);
    if (!waits) {
        zox_each_child(world, tree->models, zox_id(Model), model) {
            waits |= zox_has(model, Generating);
        }
    }
    return waits;
}

// stands one in a chunk's columns (its tunk's maps, depth deep) whose models aren't grown yet
static byte grown_trees_wait(ecs* world, entity realm, entity tunk, const BiomeLinks* biomes, byte depth) {
    const BiomeMap* biome_map = zox_get(tunk, BiomeMap);
    const VegetationMap* plants = zox_get(tunk, VegetationMap);
    const int length = octree_size(depth);
    int looked = -1;
    for (int x = 0; x < length; x++)
    for (int y = 0; y < length; y++) {
        const byte2 column = { x, y };
        if (getv_VegetationMap(plants, depth, column) != zox_vegetation_trees) {
            continue;
        }
        const byte biome = getv_BiomeMap(biome_map, depth, column);
        if (biome == looked || biome >= biomes->length) {
            continue;
        }
        looked = biome;
        const GrownTree tree = grown_tree_of(world, realm, biomes->value[biome]);
        if (tree.tree && grown_tree_waits(world, &tree)) {
            return 1;
        }
    }
    return 0;
}

static byte grown_tree_direction(int3 place) {
    return position_seed(1, place) & 3;
}

// the block of its trunk h over its lowest (over 0), off it in the world; 0 past where it forks
byte grown_tree_trunk(ecs* world, entity models, byte cube, int3 place, int h, int3* off) {
    const entity model = block_vox_model(world, models, place);
    if (!zox_valid(model) || !zox_has(model, ModelLimbs) ||
        !limbs_trunk_block(zox_get(model, ModelLimbs), octree_size(zox_getv(model, NodeDepth)), cube, h, off))
    {
        return 0;
    }
    *off = block_direction_offset(grown_tree_direction(place), *off);
    return 1;
}

// how many blocks of trunk the one standing at place has: the wood it breaks into (pickups/sys/drops.c)
byte grown_tree_height(ecs* world, entity tree, int3 place) {
    const entity models = zox_get_link(world, tree, ModelLink);
    int3 off;
    byte height = 1;
    while (grown_tree_trunk(world, models, block_cube_blocks(world, tree), place, height, &off)) {
        height++;
    }
    return height;
}

// base: its lowest block in the world, chunk: the chunk's lowest corner
static void grown_tree_draw(ecs* world, chunk_voxels voxels, BlockDatas* datas, byte depth, int3 chunk, int3 base,
    const GrownTree* tree)
{
    const int side = octree_size(depth);
    int3 under = int3_zero, off = int3_zero;
    for (int h = 0; !h || (tree->trunk && grown_tree_trunk(world, tree->models, tree->cube, base, h, &off)); h++) {
        const int3 at = int3_sub(int3_add(base, off), chunk);
        if (at.x < 0 || at.z < 0 || at.x >= side || at.z >= side) {
            return;     // leant out of its columns: no taller, in the chunk over it too
        }
        if (at.y >= 0 && at.y < side) {
            const byte3 position = { at.x, at.y, at.z };
            set_chunk_voxel(voxels, depth, position, h ? tree->trunk : tree->tree, 0);
            set_block_data(datas, position, h ? block_offset_encode(int3_sub(under, off)) : 1 + grown_tree_direction(base));
        }
        under = off;
    }
}

// how far a biome's trees' crowns reach (Radius), blocks, 0 for trees of blocks: their grid keeps them apart
static inline byte biome_tree_reach(ecs* world, entity biome) {
    const entity tree = biome_block(world, biome, zox_id(BlockTree));
    return tree && zox_has(tree, Radius) ? zox_getv(tree, Radius) : 0;
}

// the most of any of a realm's
static inline byte realm_tree_reach(ecs* world, const BiomeLinks* biomes) {
    byte reach = 0;
    for (int i = 0; i < biomes->length; i++) {
        reach = byte_max(reach, biome_tree_reach(world, biomes->value[i]));
    }
    return reach;
}
