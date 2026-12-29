// switches the block with its base at base on or off, by its kind (block_use's): a door swings, a gravity cube's field is worked out again
static void block_switch_as(ecs* world, entity terrain, entity realm, int3 base, byte on) {
    const entity kind = realm_voxel_block(world, realm, terrain_voxel_at(world, terrain, base));
    if (!zox_valid(kind) || zox_has(kind, BlockFiller) || (terrain_active_at(world, terrain, base) != 0) == (on != 0)) {
        return;
    }
    if (zox_has(kind, BlockDoor)) {
        door_switch(world, terrain, realm, base, on);
        return;
    }
    block_switch(world, terrain, realm, base, on);
    if (zox_has(kind, BlockGravity)) {
        gravity_dirty_around(world, terrain, base);
    }
}

// what another machine switched (chunks3/edits), a frame after its voxel is put in
void heard_switches_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(HeardSwitches);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(HeardSwitches, switches);
        const entity terrain = zox_get_parent(world, e);
        const entity realm = zox_valid(terrain) ? zox_get_parent(world, terrain) : 0;
        for (int j = 0; j < switches->length;) {
            const HeardSwitch heard = switches->value[j];
            if (heard.waits) {
                switches->value[j++].waits--;
                continue;
            }
            if (realm) {
                block_switch_as(world, terrain, realm, chunk_block_position(world, e, heard.position), heard.on);
            }
            remove_at_HeardSwitches(switches, j);
        }
        if (!switches->length) {
            zox_remove(e, SwitchesHeard);
        }
    }
    zox_sys_on_end();
} zoxd_system(heard_switches_system);
