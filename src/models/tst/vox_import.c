// tst: vox_import, a vox file with a .txt beside it is scaled up to the finest Block Res by the depth it was made at, so a hat
//  made at 16 voxels is the size it should be on a body of Block Res 5 (it was half)
//  - the same 16 wide model written twice by hand, one with "depth 4" beside it: that one imports at depth 5, twice as big and
//      8 voxels for each of its own; the other as it was
//  - each found by its file's name once it's loaded
//  - run: bash bsh/tst.sh vox_import
static const char* zox_tst_vox_import_names[2] = { "made_at_4", "as_it_was" };
static entity zox_tst_vox_import_files[2] = { 0 };

// the filled voxels of a vox at its depth
static inline int zox_tst_vox_import_filled(ecs* world, entity vox) {
    const byte depth = zox_getv(vox, NodeDepth);
    const int3 size = zox_getv(vox, ChunkSize);
    const VoxelNode* node = zox_get(vox, VoxelNode);
    int filled = 0;
    byte3 p;
    for (p.x = 0; p.x < size.x; p.x++) {
        for (p.y = 0; p.y < size.y; p.y++) {
            for (p.z = 0; p.z < size.z; p.z++) {
                byte3 q = p;
                filled += get_sub_node_voxel(node, &q, depth) != 0;
            }
        }
    }
    return filled;
}

// a file as the file manager finds one (saves/ins/files.c)
static entity zox_tst_vox_import_file(ecs* world, const char* name) {
    char file[64];
    snprintf(file, sizeof(file), "%s.vox", name);
    const char* path = zox_tst_path(file);
    VoxelNode root;
    create_VoxelNode(&root);
    set_VoxelNode(&root, 4, (byte3) { 0, 0, 0 }, 1);
    set_VoxelNode(&root, 4, (byte3) { 15, 5, 9 }, 1);
    color_rgb colors[] = { { 200, 60, 60 } };
    const ColorRGBs palette = { .length = 1, .value = colors };
    zox_tst_check(write_vox(path, &root, &palette, 4, (int3) { 16, 6, 10 }), "[%s] wasn't written", path);
    collapse_VoxelNode(&root);
    const entity e = zox_new();
    zox_add(e, VoxFile);
    zox_add(e, Loading);
    set_FolderPath(world, e, path);
    zox_add(e, Initialize);
    return e;
}

byte zox_tst_vox_import_ready(ecs* world) {
    if (!files_hashmap_voxes) {
        return 0;
    }
    if (!zox_tst_vox_import_files[0]) {
        FILE* settings = fopen(zox_tst_path("made_at_4.txt"), "w");
        if (settings) {
            fputs("depth 4\n", settings);
            fclose(settings);
        }
        for (int i = 0; i < 2; i++) {
            zox_tst_vox_import_files[i] = zox_tst_vox_import_file(world, zox_tst_vox_import_names[i]);
        }
        return 0;
    }
    zox_tst_waiting = "the vox files loaded";
    return !zox_has(zox_tst_vox_import_files[0], Loading) && !zox_has(zox_tst_vox_import_files[1], Loading);
}

void zox_tst_vox_import_check(ecs* world) {
    const byte depths[2] = { 5, 4 };
    const int3 sizes[2] = { { 32, 12, 20 }, { 16, 6, 10 } };
    const int voxels[2] = { 2 * 8, 2 };
    for (int i = 0; i < 2; i++) {
        const char* name = zox_tst_vox_import_names[i];
        const entity model = string_hashmap_get(files_hashmap_voxes, new_string_data(name));
        const entity vox = zox_valid(model) ? get_model_vox(world, model) : 0;
        zox_tst_check(zox_valid(vox), "no vox [%s]", name);
        if (!zox_valid(vox)) {
            continue;
        }
        const int3 size = zox_getv(vox, ChunkSize);
        const byte depth = zox_getv(vox, NodeDepth);
        const int filled = zox_tst_vox_import_filled(world, vox);
        zox_tst_check(depth == depths[i], "[%s] imported at depth [%i], not [%i]", name, depth, depths[i]);
        zox_tst_check(int3_equals(size, sizes[i]), "[%s] is [%ix%ix%i], not [%ix%ix%i]", name,
            size.x, size.y, size.z, sizes[i].x, sizes[i].y, sizes[i].z);
        zox_tst_check(filled == voxels[i], "[%s] has [%i] voxels, not [%i]", name, filled, voxels[i]);
        zox_tst_check(zox_getv(model, MaxRenderDepth) >= depth, "[%s] renders at most depth [%i]", name, zox_getv(model, MaxRenderDepth));
    }
}
