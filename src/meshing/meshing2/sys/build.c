// the blocks an atlas has the pictures of, with their rules
static void tile_mesh2_blocks(ecs* world, entity atlas, PlaceBlocks* blocks) {
    zox_each_link(world, atlas, TilemapTextureLinks, texture) {
        const entity block = get_block_link(world, texture);
        if (block && !blocks->blocks[zox_getv(block, TilemapIndex)]) {
            place_blocks_add(world, blocks, block);
        }
    }
}

// a chunk's tree and those of the eight beside it, NULL where there's none
static void tile_mesh2_around(ecs* world, entity chunk, int2 position, const TileNode* own, const TileNode* around[9]) {
    entity chunks[9];
    find_chunks2_around(world, zox_get_parent(world, chunk), position, chunks);
    for (int i = 0; i < 9; i++) {
        around[i] = i == 4 ? own : chunks[i] ? zox_get(chunks[i], TileNode) : NULL;
    }
}

// meshes the tiles of a chunk that changed, or that has one beside it that did (chunks2's Dirty)
//  - the looks of its outer tiles need the chunks beside it, and the rules their blocks: no term gives an entity's neighbours
//  - a tile is written between two merges, by an observer or the main thread, never beside this
void tile_mesh2_build_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(MeshVertices2D);
    zox_sys_out(MeshUVs);
    zox_sys_out(MeshIndicies);
    zox_sys_in_up(TileNode);
    zox_sys_in_up(Chunk2Position);
    PlaceBlocks blocks = { 0 };
    entity blocks_atlas = 0;
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(MeshVertices2D, vertices);
        zox_sys_o(MeshUVs, uvs);
        zox_sys_o(MeshIndicies, indices);
        const entity atlas = zox_get_link(world, zox_get_link(world, e, MaterialLink), MeshTextureLink);
        if (!atlas || zox_has(atlas, Generating)) {
            continue;
        }
        const TilemapUVs* origins = zox_get(atlas, TilemapUVs);
        if (!origins || !origins->length) {
            continue;
        }
        if (blocks_atlas != atlas) {
            blocks = (PlaceBlocks) { 0 };
            tile_mesh2_blocks(world, atlas, &blocks);
            blocks_atlas = atlas;
        }
        const TileNode* around[9] = { [4] = up_TileNode };
        if (blocks.any) {
            tile_mesh2_around(world, up_TileNode_e, up_Chunk2Position->value, up_TileNode, around);
        }
        build_tile_mesh2(world, around, &blocks, up_Chunk2Position->value, origins, vertices, uvs, indices);
        zox_add(e, MeshDirty);
        generate_end(world, e, zox_id(GenerateTileMesh2));
    }
    zox_sys_on_end();
} zoxd_system(tile_mesh2_build_system);

// meshes a chunk's tiles of its material's block, a liquid, when they changed or one's beside it did
void liquid_mesh2_build_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(MeshVertices2D);
    zox_sys_out(MeshUVs);
    zox_sys_out(MeshIndicies);
    zox_sys_in_up(TileNode);
    zox_sys_in_up(Chunk2Position);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(MeshVertices2D, vertices);
        zox_sys_o(MeshUVs, uvs);
        zox_sys_o(MeshIndicies, indices);
        const entity liquid = get_block_link(world, zox_get_link(world, e, MaterialLink));
        if (liquid) {
            const TileNode* around[9];
            tile_mesh2_around(world, up_TileNode_e, up_Chunk2Position->value, up_TileNode, around);
            build_liquid_mesh2(around, zox_getv(liquid, TilemapIndex), vertices, uvs, indices);
            zox_add(e, MeshDirty);
        }
        generate_end(world, e, zox_id(GenerateTileMesh2));
    }
    zox_sys_on_end();
} zoxd_system(liquid_mesh2_build_system);
