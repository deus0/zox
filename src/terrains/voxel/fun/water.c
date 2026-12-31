// a realm's liquids by their level (doc/features/water.md Levels): each a source (level 8: BlockWater, BlockOil) and its
//  flowing blocks 7 to 1 (BlockWaterFlowing, linked to their source: LiquidLink)
//  - what level a voxel is: its block_level_of, 0 not a liquid
//  - which voxel a level of a liquid is, for water to flow: WaterLevels
#define zox_liquids_max 4
typedef struct {
    entity voxel[zox_liquids_max][zox_water_level_source + 1];    // a liquid's level's block, 0 none
    byte count;
} WaterLevels;

// fills levels from the realm's blocks, 0 if it has no liquids
static inline byte water_levels_get(ecs* world, entity realm, WaterLevels* levels) {
    memset(levels, 0, sizeof(WaterLevels));
    if (!zox_valid(realm) || !zox_has(realm, BlockLinks)) {
        return 0;
    }
    const BlockLinks* blocks = zox_get(realm, BlockLinks);
    entity sources[zox_liquids_max];
    // the sources first, a liquid each, then each flowing block under its source's (water's without a link)
    for (int i = 0; i < blocks->length; i++) {
        const entity block = blocks->value[i];
        if (levels->count < zox_liquids_max && block_level_of(world, block) == zox_water_level_source) {
            sources[levels->count] = block;
            levels->voxel[levels->count++][zox_water_level_source] = block;
        }
    }
    for (int i = 0; i < blocks->length; i++) {
        const entity block = blocks->value[i];
        const byte level = block_level_of(world, block);
        if (!level || level >= zox_water_level_source) {
            continue;
        }
        const entity source = zox_get_link(world, block, LiquidLink);
        byte liquid = 0;
        for (byte l = 0; l < levels->count; l++) {
            if (sources[l] == source) {
                liquid = l;
            }
        }
        levels->voxel[liquid][level] = block;
    }
    return levels->count != 0;
}

// a voxel's liquid, its index in voxel, by its level
static inline byte water_liquid_of(const WaterLevels* levels, entity voxel, byte level) {
    byte liquid = 0;
    while (liquid + 1 < levels->count && levels->voxel[liquid][level] != voxel) {
        liquid++;
    }
    return levels->voxel[liquid][level] == voxel ? liquid : 0;
}
