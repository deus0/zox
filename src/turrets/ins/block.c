// makes a block a kind of turret: its base's model is the block's, its head another, its range in blocks
void block_set_turret(ecs* world, entity block, entity head, float range, float2 motor) {
    zox_add(block, BlockTurret);
    zox_add(block, BlockClinging);
    zox_setv(block, RadiusFloat, range);
    zox_setv(block, TurretMotor, motor);
    zox_link(world, block, TurretHeadLink, head);
}
