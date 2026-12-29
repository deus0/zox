// a table of what a realm's blocks are (link_table), each asked as its voxel is met: block_table(solidity, realm, block_solidity_of)
//  - every block the same (as a voxel past its blocks) if the realm has none
#define block_table(table, realm, ask) { \
    const entity realm_ = realm; \
    const BlockLinks* blocks_ = zox_valid(realm_) ? zox_get(realm_, BlockLinks) : NULL; \
    link_table_of(table, world, blocks_ ? blocks_->value : NULL, blocks_ ? blocks_->length : 0, ask); \
}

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

// each voxel value's material whole, 256 of them: for a shader, or a tool
static inline void get_block_materials(ecs* world, entity realm, byte* bytes) {
    link_table materials = { 0 };
    block_table(materials, realm, block_material_of);
    link_table_copy(&materials, bytes, 256);
}

// does a neighbor of this material hide a face of that material
static inline byte block_material_hides(byte neighbor, byte material) {
    return neighbor == zox_block_material_solid || (neighbor && neighbor == material);
}
