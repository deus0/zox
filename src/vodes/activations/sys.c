// how a kind of block is used, its tag; 0 if it has no use
static entity block_use_kind(ecs* world, entity kind) {
    const entity uses[] = { zox_id(BlockDoor), zox_id(BlockBed), zox_id(BlockChest), zox_id(BlockSign), zox_id(BlockSignMounted),
        zox_id(BlockGravity) };
    for (uint i = 0; zox_valid(kind) && i < sizeof(uses) / sizeof(*uses); i++) {
        if (zox_has_id(kind, uses[i])) {
            return uses[i];
        }
    }
    return 0;
}

// uses the block with a part at block, by its kind: a door opens or shuts, a bed is slept in, a sign is reworded, a
//  gravity cube switches on or off (its field round it worked out again, src/terrains/voxel/gravity); 0 if it's none of them
//  - from a worker too (block_activate_system): block data under its chunks' locks, the rest deferred
byte block_use(ecs* world, entity user, entity terrain, entity realm, int3 block) {
    int3 base;
    const entity kind = multi_block_base_at(world, terrain, realm, block, &base);
    const entity use = block_use_kind(world, kind);
    if (!use) {
        return 0;
    }
    if (use == zox_id(BlockDoor)) {
        return door_toggle(world, terrain, realm, base);
    } else if (use == zox_id(BlockBed)) {
        character_sleep(world, user, base);
        return 1;
    } else if (use == zox_id(BlockChest)) {
        chest_use(world, user, base);
        return 1;
    } else if (use == zox_id(BlockSign) || use == zox_id(BlockSignMounted)) {
        sign_use(world, user, base);
        return 1;
    } else if (use == zox_id(BlockGravity)) {
        block_toggle(world, terrain, realm, base);
        gravity_dirty_around(world, terrain, base);
        return 1;
    }
    return 0;
}

// the block a user's ray is on, in its reach: its place and terrain, 0 if on none
//  - a caster for a character (an XR hand: CharacterLink) uses it for it (user), in its reach
static byte block_use_aim(ecs* world, entity e, entity* user, entity* terrain, int3* block) {
    const RaycastVoxelData* ray = raycast_of(world, e);
    const entity linked = zox_get_link(world, e, CharacterLink);
    *user = zox_valid(linked) ? linked : e;
    if (!ray || (ray->result != rayhit_terrain && ray->result != rayhit_block_vox) ||
        !zox_has(raycaster_of(world, *user), RaycastRange) || ray->distance > raycast_range_of(world, *user) ||
        !zox_valid(ray->chunk) || !zox_has(ray->chunk, ChunkPosition)) {
        return 0;
    }
    *terrain = zox_get_parent(world, ray->chunk);
    *block = chunk_block_position(world, ray->chunk, ray->positionl);
    return 1;
}

// whether a use by e is a block's: what its ray is on, in reach, has one (block_activate_system uses it)
byte block_use_aimed(ecs* world, entity e) {
    entity user, terrain;
    int3 block, base;
    return block_use_aim(world, e, &user, &terrain, &block) &&
        block_use_kind(world, multi_block_base_at(world, terrain, zox_get_parent(world, terrain), block, &base)) != 0;
}

// NOTE: Uses the block its ray is on, in reach, the frame it right clicks: by the block's kind
//  - multithreaded: a door's toggle writes its chunks' block data under their locks, its sets are deferred, its sound
//    spawns on the main thread (DoorSound)
void block_activate_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TriggerActionB);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TriggerActionB, trigger);
        entity user, terrain;
        int3 block;
        if (trigger->value == zox_dirty_active && block_use_aim(world, e, &user, &terrain, &block)) {
            block_use(world, user, terrain, zox_get_parent(world, terrain), block);
        }
    }
    zox_sys_on_end();
} zoxd_system(block_activate_system);
