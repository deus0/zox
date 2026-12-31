// is a block one a body is stopped by, not air to it (entity_table)
byte block_collides(ecs* world, entity block) {
    return zox_getv(block, BlockCollider) != zox_block_air;
}
