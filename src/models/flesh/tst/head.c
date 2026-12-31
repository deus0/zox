// a head by itself to test a skin on: round, 64 voxels a cube, of a person of 4 heads, with a graph's lines on it before its skin
#define zox_tst_head_depth 6
#define zox_tst_head_voxels 14.4f       // 0.9 of its cube a person of 4 heads

// (heads: how many of its heads a person is tall)
entity zox_tst_head_graph(ecs* world, const char* name, byte heads, const char* lines, const char* skin) {
    char text[1024], file_name[64];
    snprintf(text, sizeof(text), "model head\nswatch skin color=200,160,140\nskeleton tall=0.9 heads=%i legs=0.4 frame=1\n"
        "flesh on=head from=0.2 to=0.8 width=0.4\n%sskin voxel=skin shade=skin %s\n", heads, lines, skin);
    snprintf(file_name, sizeof(file_name), "%s.graph", name);
    const char* path = zox_tst_path(file_name);
    FILE* file = fopen(path, "w");
    if (!file) {
        return 0;
    }
    fputs(text, file);
    fclose(file);
    return load_nodegraph(world, 0, path);
}

static entity zox_tst_head(ecs* world, const char* name, const char* lines, const char* skin) {
    const entity model = spawn_vox_unmeshed(world, 0, "tst_head", zox_tst_head_depth);
    set_block_vox_graph(world, model, zox_tst_head_graph(world, name, 4, lines, skin));
    return model;
}

// how far to the front (way 1) or the back it goes, aside of its middle at a height, in voxels
static int zox_tst_body_end(ecs* world, entity model, int aside, int y, sbyte way) {
    const int side = octree_size(zox_tst_head_depth);
    byte* voxels = malloc(side * side * side);
    octree_fill_grid(*zox_get(model, VoxelNode), 0, zox_tst_head_depth, int3_zero, int3_zero, voxels, side, 0);
    int end = -1;
    for (int z = 0; z < side; z++) {
        const int at = way > 0 ? z : side - 1 - z;
        end = voxels[((side / 2 + aside) * side + y) * side + at] ? at : end;
    }
    free(voxels);
    return end;
}

// its head's middle, up of its height
static int zox_tst_head_end(ecs* world, entity model, float up, sbyte way) {
    return zox_tst_body_end(world, model, 0, zox_tst_head_voxels * (3 + up), way);
}
