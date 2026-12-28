// a turret's block vox spawned: its parts made
void turret_on_spawned(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity block = zox_get_link(world, e, BlockLink);
        const entity chunk = zox_get_link(world, e, ChunkLink);
        const entity terrain = zox_valid(chunk) ? zox_get_parent(world, chunk) : 0;
        if (zox_valid(block) && zox_has(block, BlockTurret) && zox_valid(terrain)) {
            vode_set_turret(world, e, block, terrain);
        }
    }
}
