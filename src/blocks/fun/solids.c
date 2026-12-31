// what a block is to a mesh, a byte each: asked by the block through an entity_table (entity_table_of(&materials, world, block_material_of))

// a block's material (zox_block_material_*), none for one without cube faces (vox models)
byte block_material_of(ecs* world, entity block) {
    if (!zox_valid(block) || !zox_has(block, BlockModel)) {
        return zox_block_material_solid;
    }
    if (zox_getv(block, BlockModel) != zox_block_solid) {
        return zox_block_material_none;
    }
    return zox_has(block, BlockMaterial) ? zox_getv(block, BlockMaterial) : zox_block_material_solid;
}

// a cube block's glow (BlockGlow, 0 none), its faces' colour alpha (MeshColors)
byte block_glow_of(ecs* world, entity block) {
    return zox_valid(block) && zox_has(block, BlockGlow) ? zox_getv(block, BlockGlow) : 0;
}

// a liquid's level (BlockWaterLevel), 0 not one
byte block_level_of(ecs* world, entity block) {
    return zox_valid(block) && zox_has(block, BlockWaterLevel) ? zox_getv(block, BlockWaterLevel) : 0;
}

// what it sounds like to be in (BlockSound), 0 nothing
entity block_sound_of(ecs* world, entity block) {
    return zox_valid(block) && zox_has(block, BlockSound) ? zox_getv(block, BlockSound) : 0;
}

// does a neighbor of this material hide a face of that material
static inline byte block_material_hides(byte neighbor, byte material) {
    return neighbor == zox_block_material_solid || (neighbor && neighbor == material);
}

// its tile's place in the tilemap (TilemapIndex), 0 none
byte block_tile_of(ecs* world, entity block) {
    return zox_valid(block) && zox_has(block, TilemapIndex) ? zox_getv(block, TilemapIndex) : 0;
}

// where its 24 uvs begin in TilemapUVs: one without a tile has the first's
static inline int tilemap_uvs_at(byte tile) {
    return (tile ? tile - 1 : 0) * 24;
}
