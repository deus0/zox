// uses terrain's texture links to generate a tilemap
void tilemap_uv_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    byte faces_per_block = 6;
    byte uvs_per_face = 4;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TilemapSize);
    zox_sys_in(TextureSize);
    zox_sys_out(TilemapUVs);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TilemapSize, map_size);
        zox_sys_i(TextureSize, size);
        zox_sys_o(TilemapUVs, uvs);
        if (!map_size->value.x) {
            zox_loge("Invalid Textures for Tilemap");
            continue;
        }
        uint texture_index = 0;
        byte generating = 0;
        entity first_texture = 0;
        byte looks = 0;     // how many places its blocks have on it
        while (1) {
            entity texture = zox_get_link_index(
                world,
                e,
                TilemapTextureLinks,
                texture_index);
            texture_index++;
            if (!texture) {
                break;
            }
            if (!first_texture) {
                first_texture = texture;
            }
            const entity drawn = get_block_link(world, texture);
            if (zox_valid(drawn) && zox_has(drawn, TilemapIndex) && zox_getv(drawn, TilemapIndex) > looks) {
                looks = zox_getv(drawn, TilemapIndex);
            }
            if (texture_generating(world, texture)) {
                // zox_logw("Block [%s:%i]'s Texture [%s] still generating...", zox_get_name(block), j, zox_get_name(texture));
                generating = 1;
                break;
            }
        }
        if (generating) {
            continue;
        }
        if (!zox_valid(first_texture)) {
            zox_loge("Invalid [first_texture] for Tilemap");
            continue;
        }
        entity realm = zox_get_link(world, e, RealmLink);
        if (!zox_valid(realm)) {
            zox_loge("Invalid [realm] for Tilemap");
            continue;
        }
        const BlockLinks* blocks = zox_get(realm, BlockLinks);

        const uint uvs_length = looks * faces_per_block * uvs_per_face;
        resize_TilemapUVs(uvs, uvs_length);
        float unit_sizef = 1.0f / ((float) map_size->value.x);
        texture_index = 0;
        while (1) {
            entity texture = zox_get_link_index(
                world,
                e,
                TilemapTextureLinks,
                texture_index);
            texture_index++;
            if (!texture) {
                break;
            }
            // Get block linked from texture
            entity block = get_block_link(world, texture);
            if (!zox_valid(block)) {
                zox_loge("Texture [%s] Block Invalid",
                    zox_get_name(texture));
                continue;
            }
            uint tilemap_index = texture_index - 1;
            const byte look = zox_has(block, TilemapIndex) ? zox_getv(block, TilemapIndex) : 0;
            if (!look) {
                continue;   // past tilemap_looks_max
            }
            // Now
            byte face_index =
                zox_has(texture, ChildIndex) ?
                    zox_getv(texture, ChildIndex) :
                    0;
            byte single_texture = zox_has(block, SingleTextureBlock);
            // NOTE: This is for single texture blocks
            byte faces =
                single_texture ?
                    faces_per_block :
                    1;
            int block_uv_index = (look - 1) * faces_per_block * uvs_per_face;
            int uv_index =
                block_uv_index +
                (single_texture ? 0 : face_index * uvs_per_face);
            int x =
            tilemap_index % map_size->value.x;
            int y =
            tilemap_index / map_size->value.x;
            // a tile's corner by its place in the map: its tiles all one size, the largest texture's (textures/sys/tilemap.c)
            const float2 tile_uv = (float2) { x * unit_sizef, y * unit_sizef };
                // face_index * uvs_per_face;
            // block_textures->length == 1 ? faces_per_block : 1;
            for (byte k = 0; k < faces; k++) {
                byte uv_face =
                    single_texture
                        ? k
                        : face_index;
                uvs->value[uv_index + 0] =
                    float2_add(
                        tile_uv,
                        float2_multiply_float(
                            voxel_face_uvs[uv_face][0], unit_sizef));
                uvs->value[uv_index + 1] =
                    float2_add(
                        tile_uv,
                        float2_multiply_float(
                            voxel_face_uvs[uv_face][1],
                            unit_sizef));
                uvs->value[uv_index + 2] =
                    float2_add(
                        tile_uv,
                        float2_multiply_float(
                            voxel_face_uvs[uv_face][2],
                            unit_sizef));
                uvs->value[uv_index + 3] =
                    float2_add(
                        tile_uv,
                        float2_multiply_float(
                            voxel_face_uvs[uv_face][3],
                            unit_sizef));
                uv_index += uvs_per_face;
            }
            if (dbg_log >= 2) {
                zox_log("   - Block [%i], Face [%i], UV Index [%i]",
                    look - 1,
                    face_index,
                    uv_index);
            }
        }
generate_end(world, e, zox_id(GenerateTilemapUVs));
        if (dbg_log) {
            zox_log("Tilemap UVs Generated: Unit Size [%ix%i] Blocks [%i] Textures [%i] MapSize [%ix%i]",
                size->value.x / map_size->value.x,
                size->value.y / map_size->value.y,
                blocks->length,
                texture_index,
                map_size->value.x,
                map_size->value.y);
        }
    }
    zox_sys_on_end();
} zoxd_system(tilemap_uv_system);

