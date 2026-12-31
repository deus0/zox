// tst: graph_in_graph, a line that runs another file's graph: a model of files gives the voxels and colours of one file with all their lines
//  - its colours are called by label in the file after it, a value on the line is the first input so called in it (or in one inside it),
//    one file is in another, and a seeded node after them is as it was
//  - a file that leads back to itself isn't loaded
//  - run: bash bsh/tst.sh graph_in_graph
static entity zox_tst_gig_graphs[2], zox_tst_gig_models[2];

static entity zox_tst_gig_file(ecs* world, const char* name, const char* text, byte load) {
    char path[256];
    snprintf(path, sizeof(path), "%s.graph", name);
    snprintf(path, sizeof(path), "%s", zox_tst_path(path));
    FILE* file = fopen(path, "w");
    if (file) {
        fputs(text, file);
        fclose(file);
    }
    return load ? load_nodegraph(world, 0, path) : 0;
}

static byte zox_tst_gig_ready(ecs* world) {
    if (!zox_tst_gig_graphs[0]) {
        zox_tst_gig_file(world, "gig_inner", "model inner\nswatch red color=200,40,40\nblock box voxel=red position=2,0,2 size=4,4,4\n", 0);
        zox_tst_gig_file(world, "gig_outer", "model outer\ngraph file=gig_inner\nswatch blue color=1,2,3\nblock box voxel=red position=8,0,2 size=2,9,2\nend cube=1\n", 0);
        zox_tst_gig_graphs[0] = zox_tst_gig_file(world, "gig_files",
            "model files\ngraph file=gig_outer size=5,6,4 blue.color=40,40,200\nblock box voxel=blue position=8,9,2 size=3,3,3\nspeckle voxel=blue count=60 position=0,0,0 size=16,16,16\nend cube=1\n", 1);
        zox_tst_gig_graphs[1] = zox_tst_gig_file(world, "gig_one", "model one\nswatch red color=200,40,40\nblock box voxel=red position=2,0,2 size=5,6,4\n"
            "swatch blue color=40,40,200\nblock box voxel=red position=8,0,2 size=2,9,2\nblock box voxel=blue position=8,9,2 size=3,3,3\nspeckle voxel=blue count=60 position=0,0,0 size=16,16,16\nend cube=1\n", 1);
        return 0;
    }
    if (!zox_tst_gig_models[0]) {
        for (int i = 0; i < 2; i++) {
            if (!zox_valid(zox_tst_gig_graphs[i])) {
                return 1;
            }
            zox_tst_gig_models[i] = spawn_vox_unmeshed(world, 0, "tst_gig", 5);
            zox_setv(zox_tst_gig_models[i], Seed, 7);
            set_block_vox_graph(world, zox_tst_gig_models[i], zox_tst_gig_graphs[i]);
        }
        return 0;
    }
    zox_tst_waiting = "both made";
    return !zox_has(zox_tst_gig_models[0], Generating) && !zox_has(zox_tst_gig_models[1], Generating);
}

static void zox_tst_gig_check(ecs* world) {
    if (!zox_tst_gig_models[0]) {
        zox_tst_check(0, "a file wasn't loaded");
        return;
    }
    zox_tst_grid files = zox_tst_grid_read(world, zox_tst_gig_models[0]), one = zox_tst_grid_read(world, zox_tst_gig_models[1]);
    const ColorRGBs* colors = zox_get(zox_tst_gig_models[0], ColorRGBs), *others = zox_get(zox_tst_gig_models[1], ColorRGBs);
    int solid = 0, off = 0;
    for (int i = 0; files.voxels && one.voxels && i < one.length * one.length * one.length; i++) {
        solid += one.voxels[i] != 0;
        off += one.voxels[i] != files.voxels[i];
    }
    zox_tst_check(solid && !off, "[%i] voxels aren't as the one file's [%i]", off, solid);
    zox_tst_check(colors->length == 2 && others->length == 2 && !memcmp(colors->value, others->value, 2 * sizeof(color_rgb)), "its [%i] colours aren't as the one file's", colors->length);
    free(files.voxels);
    free(one.voxels);
    zox_tst_gig_file(world, "gig_round", "model round\ngraph file=gig_back\n", 0);
    zox_tst_check(!zox_tst_gig_file(world, "gig_back", "model back\ngraph file=gig_round\n", 1), "a file that leads back to itself was loaded");
}
