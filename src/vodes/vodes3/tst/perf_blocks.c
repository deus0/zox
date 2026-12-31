// tst: perf_realm_blocks, what a realm's blocks cost a chunk: what each is asked for its materials, its mesh, its lights and
//  a block model's (collections entity_table), the realm 210 blocks (a game's) then 255
//  - bare: the chunk3 parent fixture, its chunks made hills of 8 blocks, the realm filled up with others none of them has
//  - its systems run by hand on this thread, each time over the 27 chunks or their meshes
//  - run: bash bsh/tst.sh perf_realm_blocks --release
#define zox_tst_prb_runs 200

static byte zox_tst_prb_ready(ecs* world) {
    return zox_valid(zox_tst_chunk3_parent_ready(world));
}

static void zox_tst_prb_hills(ecs* world, entity chunk) {
    const byte depth = zox_getv(chunk, NodeDepth), length = octree_size(depth);
    const int3 p = int3_scale(zox_getv(chunk, ChunkPosition), length);
    const chunk_voxels voxels = chunk_voxels_of(world, chunk);
    const entity* blocks = zox_get(zox_tst_chunks_realm, BlockLinks)->value;
    collapse_VoxelNode(voxels.tree);
    *voxels.tree = octree_leaf(0);
    for (byte x = 0; x < length; x++) for (byte z = 0; z < length; z++) {
        const int height = 8 + (int) (sinf((p.x + x) * 0.3f) * 5 + cosf((p.z + z) * 0.4f) * 3);
        for (byte y = 0; y < length; y++) {
            const byte water = p.y + y >= height && p.y + y < 6;
            if (p.y + y < height || water) {
                set_chunk_voxel(voxels, depth, (byte3) { x, y, z }, blocks[water ? 4 : (x / 4 + y / 4 + z / 4) % 3], 0);
            }
        }
    }
    reduce_VoxelNode(voxels.tree);
}

static void zox_tst_prb_fill(ecs* world, int length) {
    while (zox_get(zox_tst_chunks_realm, BlockLinks)->length < length) {
        zox_tst_blocks_add(world, zox_tst_chunks_realm, zox_block_material_solid, color_white);
    }
}

static void zox_tst_prb_check(ecs* world) {
    zox_disable_process_skips = 1;
    zox_chunks3_gpu_meshing = 0;
    entity chunks[27], meshes[27];
    const entity tilemap = zox_get_link(world, zox_tst_chunks_realm, Tilemap);
    for (int i = 0; i < 27; i++) {
        chunks[i] = zox_tst_chunk_at(world, (int3) { i / 9 - 1, i / 3 % 3 - 1, i % 3 - 1 });
        zox_tst_prb_hills(world, chunks[i]);
        const entity material = spawn_chunk_material(world, chunks[i], zox_block_material_solid, tilemap);
        meshes[i] = spawn_chunk_mesh_textured(world, material, float4x4_identity, zox_getv(chunks[i], NodeDepth), 0, tilemap,
            zox_block_material_solid);
    }
    const int lengths[] = { 210, 255 };
    for (int l = 0; l < 2; l++) {
        zox_tst_prb_fill(world, lengths[l]);
        zox_tst_bench kinds = { 0 }, mesh = { 0 }, smooth = { 0 }, flood = { 0 }, model = { 0 };
        uint mask = 0, vertices = 0;
        float bright = 0;
        for (int run = 0; run < zox_tst_prb_runs; run++) {
            double began = get_time_ms();
            for (int i = 0; i < 27; i++) {
                mask |= chunk_mesh_material_mask(world, chunks[i]);
            }
            zox_tst_bench_add(&kinds, get_time_ms() - began, 27 * 1000);
            for (int i = 0; i < 27; i++) {
                zox_add(meshes[i], BuildMesh);
            }
            began = get_time_ms();
            zox_run(world, zox_id(chunk_textured_build_system));
            zox_tst_bench_add(&mesh, get_time_ms() - began, 27 * 1000);
            vertices = zox_get(meshes[13], MeshVertices)->length;
            began = get_time_ms();
            zox_run(world, zox_id(build_smooth_lights_system));
            zox_tst_bench_add(&smooth, get_time_ms() - began, 27 * 1000);
            for (int i = 0; i < 27; i++) {
                a_LightQueue(zox_getm(chunks[i], LightQueue), (LightUpdate) { .pos = { 8, 8, 8 }, .light = darklight,
                    .depth = zox_getv(chunks[i], NodeDepth), .distance = 1 });
            }
            began = get_time_ms();
            zox_run(world, zox_id(light_flood_system));
            zox_tst_bench_add(&flood, get_time_ms() - began, 27 * 1000);
            began = get_time_ms();
            for (int i = 0; i < 27; i++) {
                bright += get_block_vox_brightness(world, chunks[i], (byte3) { 8, 15, 8 }, zox_light_sky);
            }
            zox_tst_bench_add(&model, get_time_ms() - began, 27 * 1000);
        }
        zox_tst_check(mask == (1 << zox_block_material_solid | 1 << zox_block_material_liquid) && vertices && bright > 0,
            "materials [%x], [%i] vertices, light [%f]", mask, vertices, bright);
        const char* names[] = { "materials", "mesh", "smooth_lights", "flood", "model_light" };
        const zox_tst_bench* benches[] = { &kinds, &mesh, &smooth, &flood, &model };
        for (int i = 0; i < 5; i++) {
            char name[64], unit[64];
            snprintf(name, sizeof(name), "%s_%i", names[i], lengths[l]);
            snprintf(unit, sizeof(unit), "us a chunk, slowest [%.3f]", benches[i]->slowest);
            zox_tst_perf(name, zox_tst_bench_average(benches[i]), unit);
        }
    }
}

void zox_tsts_perf_blocks() {
    zox_tst_add("perf_realm_blocks", zox_tst_prb_ready, zox_tst_prb_check, 60);
    zox_tst_set_setup("perf_realm_blocks", NULL, 1);
    zox_tst_set_perf("perf_realm_blocks");
}
