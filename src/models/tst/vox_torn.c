// A truncated .vox file must be refused, and the failed read must leave nothing behind: the caller disposes
//  after every read, so dangling pointers in vox_file would be freed a second time here.
static byte vox_torn_ready(ecs* world) {
    (void) world;
    return 1;
}

static void vox_torn_check(ecs* world) {
    (void) world;
    const int3 size = { 7, 5, 3 };
    const int3 first = { 1, 4, 0 }, second = { 6, 2, 2 };
    VoxelNode root;
    create_VoxelNode(&root);
    set_VoxelNode(&root, 3, (byte3) { first.x, first.y, first.z }, 1);
    set_VoxelNode(&root, 3, (byte3) { second.x, second.y, second.z }, 2);
    color_rgb colors[] = { { 64, 17, 241 }, { 142, 232, 71 } };
    const ColorRGBs palette = { .length = 2, .value = colors };
    const char* path = zox_tst_path("torn.vox");
    const byte saved = write_vox(path, &root, &palette, 3, size);
    collapse_VoxelNode(&root);
    zox_tst_check(saved, "the voxel fixture failed to export");
    if (!saved) {
        return;
    }
    vox_file imported = { 0 };
    zox_tst_check(read_vox(path, &imported) == EXIT_SUCCESS, "the whole file did not import");
    dispose_vox_file(&imported);
    // cut the file in half: the reader must refuse it and leave every pointer NULL
    FILE* good = fopen(path, "rb");
    zox_tst_check(good != NULL, "the whole file could not be opened");
    if (!good) {
        return;
    }
    const long full_size = get_file_size(good);
    fclose(good);
    const long half_size = full_size / 2;
    byte* buf = zox_malloc(half_size);
    if (!buf) {
        return;
    }
    good = fopen(path, "rb");
    const long got = good ? fread(buf, 1, half_size, good) : 0;
    if (good) fclose(good);
    const char* half_path = zox_tst_path("torn_half.vox");
    FILE* half = fopen(half_path, "wb");
    zox_tst_check(half != NULL, "the torn file could not be written");
    if (half) {
        fwrite(buf, 1, got, half);
        fclose(half);
    }
    zox_free(buf);
    zox_tst_check(got == half_size, "the first half could not be read back");
    vox_file torn = { 0 };
    const byte refused = read_vox(half_path, &torn) == EXIT_FAILURE;
    zox_tst_check(refused, "the half file imported as if it were whole");
    dispose_vox_file(&torn);
}
