// TilemapUVs stores an atlas origin for each look of each TilemapIndex (block2_uv). Negative origins are unassigned.
static inline int block2_uv(byte index, byte look) {
    return look * 256 + index;
}

entity spawn_tilemap2(ecs* world, entity realm) {
    entity_array_d* textures = create_entity_array_d(initial_dynamic_array_size);
    iter children = zox_children(world, realm);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            if (!zox_has(children.entities[i], Block2) || zox_getv(children.entities[i], BlockMaterial) == zox_block_material_liquid) {
                continue;
            }
            iter looks = zox_children(world, children.entities[i]);
            while (zox_children_next(looks)) {
                for (int j = 0; j < looks.count; j++) {
                    if (zox_has(looks.entities[j], Texture)) {
                        entity_array_d_add(textures, looks.entities[j]);
                    }
                }
            }
        }
    }
    if (!textures->size) {
        dispose_entity_array_d(textures);
        return 0;
    }
    zox_instance(prefab_tilemap);
    zox_set_unique_name(e, "tilemap2");
    zox_set_parent(world, e, realm);
    zox_add(e, Tilemap2);
    for (size_t i = 0; i < textures->size; i++) {
        zox_link(world, e, TilemapTextureLinks, textures->data[i]);
    }
    zox_setv(e, TilemapSize, int2_single(next_power_of_two_root(textures->size)));
    dispose_entity_array_d(textures);
    generate_begin(world, e, zox_id(GenerateTilemap));
    return e;
}

void tilemap2_uv_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TilemapSize);
    zox_sys_out(TilemapUVs);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TilemapSize, size);
        zox_sys_o(TilemapUVs, uvs);
        resize_TilemapUVs(uvs, block2_uv(0, block2_looks));
        for (int slot = 0; slot < uvs->length; slot++) {
            uvs->value[slot] = (float2) { -1, -1 };
        }
        for (uint slot = 0;; slot++) {
            const entity texture = zox_get_link_index(world, e, TilemapTextureLinks, slot);
            if (!texture) {
                break;
            }
            const entity block = get_block_link(world, texture);
            const TilemapIndex* index = block ? zox_get(block, TilemapIndex) : NULL;
            if (index && index->value) {
                uvs->value[block2_uv(index->value, zox_getv(texture, ChildIndex))] = (float2) {
                    (float) (slot % size->value.x) / size->value.x,
                    (float) (slot / size->value.x) / size->value.y
                };
            }
        }
        generate_end(world, e, zox_id(GenerateTilemapUVs));
    }
    zox_sys_on_end();
} zoxd_system(tilemap2_uv_system);
