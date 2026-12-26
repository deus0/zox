// a solid block a player places fades in (doc/design/blocks.md, the Fades setting), as models and chunks do
//  - its voxel's there at once (collisions, light, saves), a vox of its model draws it (prefab_block_placed) till it's
//      in, then its chunk does (block_crack_handoff_system)
//  - broken or replaced before that, its vox goes with it

// a chunk's block still fading in at a voxel, 0 if none
static inline entity block_placed_at(ecs* world, entity chunk, byte3 position) {
    iter it = zox_children(world, chunk);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has(e, BlockStandIn) && zox_has(e, VoxelDrawn) && byte3_equals(zox_getv(e, VoxelLocalPosition), position)) {
                const entity found = e;
                zox_children_end(it);
                return found;
            }
        }
    }
    return 0;
}

// a cube of the chunk's solid mesh: not a vode (it fades in by itself), nor one seen through
static inline byte block_fades_placed(ecs* world, entity meta) {
    return zox_valid(meta) && !zox_valid(zox_get_link(world, meta, BlockPrefabLink)) &&
        (!zox_has(meta, BlockMaterial) || zox_getv(meta, BlockMaterial) == zox_block_material_solid);
}

void block_placed_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(VoxelNodeQueue);
    zox_sys_in(ChunkPosition);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(VoxelNodeQueue, queue);
        zox_sys_i(ChunkPosition, chunk_position);
        for (size_t j = 0; j < queue->count; j++) {
            const VoxelNodeUpdate* update = &queue->ptr[j];
            if (update->state != zox_voxel_queue_post) {
                continue;
            }
            const entity was = zox_has(e, VoxelsDrawn) ? block_placed_at(world, e, update->position) : 0;
            if (was) {
                zox_delete(was);
            }
            const entity manager = zox_get_link(world, e, BlockManagerLink);
            if (!mesh_fades || !update->value || update->origin != zox_voxel_origin_player || !zox_valid(manager)) {
                continue;
            }
            const BlockLinks* blocks = zox_get(manager, BlockLinks);
            const entity meta = update->value <= blocks->length ? blocks->value[update->value - 1] : 0;
            if (!block_fades_placed(world, meta)) {
                continue;
            }
            const entity terrain = zox_get_parent(world, e);
            const float scale = zox_getv(terrain, BlockScale);
            const float3 center = local_block_position_to_real_position(update->position, chunk_position->value,
                zox_getv(terrain, NodeDepth), scale);
            const entity placed = spawn_block_stand_in(world, prefab_block_placed, meta, update->value, update->position,
                center, scale);
            if (!placed) {
                continue;
            }
            zox_set_parent_non_fragment(world, placed, e);
            light_block_stand_in(world, placed, e, update->position, center, scale);
            mesh_fade_in(world, placed);
            if (!zox_has(e, VoxelsDrawn)) {
                zox_add(e, VoxelsDrawn);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(block_placed_system);

// one that's in: its chunk's to draw again (VoxelDrawn's cleanup meshes it)
void block_placed_shown_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_remove(e, VoxelDrawn);
        hand_back_block_stand_in(world, e);
    }
    zox_sys_on_end();
} zoxd_system(block_placed_shown_system);
