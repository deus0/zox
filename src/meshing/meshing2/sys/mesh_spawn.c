// a drawn terrain's new chunk: a ChunkMaterial for each of its terrain's materials
void chunk2_mesh_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_each_child(world, zox_get_parent(world, e), zox_id(Material), material) {
            spawn_chunk2_material(world, e, material);
        }
        zox_add(e, Chunk2Meshed);
    }
    zox_sys_on_end();
} zoxd_system(chunk2_mesh_spawn_system);
