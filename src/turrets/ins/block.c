// makes a block a kind of turret: its base's model is the block's, its head another, what it attacks with, its range in blocks
//  - its shots spare blocks: one watching a wall all night mustn't take it down
void block_set_turret(ecs* world, entity block, entity head, entity skill, float range, float2 motor) {
    zox_add(block, BlockTurret);
    zox_add(block, BlockClinging);
    zox_add(block, BlockPlacer);
    zox_setv(block, RadiusFloat, range);
    zox_setv(block, TurretMotor, motor);
    zox_link(world, block, TurretHeadLink, head);
    zox_link(world, block, TurretSkillLink, skill);
    zox_add(skill, SkillSparesBlocks);
}
