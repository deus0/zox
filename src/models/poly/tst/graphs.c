// tst: poly_graphs, the models of res/graphs/poly by their graphs: a cake, a telephone, a desk, a keyboard, a portal gun, a gate, a tree, a fountain, a courtyard of other models,
//    what a test chamber has and a robot
//  - each as its file has it and with values of its own, all with no error and no two colours' faces on each other, which flicker; how large they are and how much is in them goes by those
//  - a value none of its lines has: said, and never built
//  - run: bash bsh/tst.sh poly_graphs --module models
static const struct {
    const char* name;
    float3 size;        // 0 any
} zox_tst_poly_models[] = {
    { "cake", { 0, 0, 0 } }, { "cake layers=4 candles=0", { 0, 0, 0 } }, { "cake cherries=0", { 0, 0, 0 } },
    { "telephone", { 0, 0, 0 } }, { "telephone rows=5 handset=0.3", { 0, 0, 0 } },
    { "desk", { 1.6f, 0.74f, 0.75f } }, { "desk width=2.2 depth=1 height=0.9", { 2.2f, 0.9f, 1 } }, { "desk drawers=0", { 1.6f, 0.74f, 0.75f } },
    { "keyboard", { 0, 0, 0 } }, { "keyboard columns=10 pad=0 tops=8", { 0, 0, 0 } },
    { "portal_gun", { 0, 0, 0 } }, { "portal_gun band=70,170,190 claws=4", { 0, 0, 0 } }, { "gate_leaf", { 0, 0, 0 } }, { "gate_frame", { 0, 0, 0 } },
    { "monitor", { 0, 0, 0 } }, { "chair feet=4", { 0, 0, 0 } },
    { "column", { 0.75f, 3, 0.75f } }, { "column height=2 turn=90", { 0.75f, 2, 0.75f } }, { "tree", { 0, 0, 0 } }, { "tree seed=4 leaves=60", { 0, 0, 0 } },
    { "street_lamp", { 0, 0, 0 } }, { "street_lamp tall=4", { 0, 0, 0 } }, { "fountain", { 0, 0, 0 } }, { "courtyard", { 0, 0, 0 } }, { "courtyard size=10 bays=4 seed=3", { 0, 0, 0 } },
    { "pressure_plate", { 0, 0, 0 } }, { "plate_pad size=1.8 light=80,200,130", { 0, 0, 0 } }, { "plate_frame size=1.8", { 0, 0, 0 } },
    { "lift_platform", { 0, 0, 0 } }, { "lift_platform size=3 high=5", { 0, 0, 0 } }, { "lift_frame high=2", { 0, 0, 0 } },
    { "ceiling_light", { 0, 0, 0 } }, { "camera", { 0, 0, 0 } }, { "wall_monitor", { 0, 0, 0 } }, { "wall_monitor lines=3 bars=4 tilt=0", { 0, 0, 0 } },
    { "wall_panel", { 0, 0, 0 } }, { "wall_panel out=1 lean=0", { 0, 0, 0 } }, { "observation_window", { 0, 0, 0 } }, { "observation_window panes=5 blinds=1", { 0, 0, 0 } },
    { "bridge_emitter", { 0, 0, 0 } }, { "bridge_emitter reach=0 wide=2", { 0, 0, 0 } }, { "workstation", { 0, 0, 0 } }, { "workstation screens=1", { 0, 0, 0 } },
    { "crate", { 0.4f, 0.4f, 0.4f } }, { "crate size=0.8 high=0.5 deep=0.6", { 0.8f, 0.5f, 0.6f } },
    { "robot", { 0, 0, 0 } }, { "robot eyes=1 tall=2", { 0, 0, 0 } }, { "robot_head smooth=0", { 0, 0, 0 } },
    { "gate_leaf wide=1.5 high=2.2", { 0.884f, 2.2f, 0.34f } }
};
#define zox_tst_poly_count ((int) (sizeof(zox_tst_poly_models) / sizeof(*zox_tst_poly_models)))
static entity zox_tst_poly_made[zox_tst_poly_count + 1];

byte zox_tst_poly_graphs_ready(ecs* world) {
    if (!zox_tst_poly_made[0]) {
        const char* const files[] = { "textures/flakes", "textures/cast", "textures/painted", "textures/brushed", "textures/rubber", "textures/wood", "textures/cloth", "textures/forged", "textures/plastic",
            "textures/hewn", "textures/bark", "textures/foliage", "poly/cake", "poly/telephone", "poly/desk", "poly/keyboard",
            "poly/portal_gun", "poly/gate_leaf", "poly/gate_frame", "poly/monitor", "poly/chair",
            "poly/column", "poly/tree", "poly/street_lamp", "poly/fountain", "poly/courtyard",
            "poly/pressure_plate", "poly/plate_pad", "poly/plate_frame", "poly/lift_platform", "poly/lift_frame", "poly/ceiling_light", "poly/camera",
            "poly/wall_monitor", "poly/wall_panel", "poly/observation_window", "poly/bridge_emitter", "poly/workstation", "poly/crate", "poly/robot", "poly/robot_head" };
        const char* up = strstr(zox_repo_dir(), "tst_module") ? "../../../" : "";
        for (size_t i = 0; i < sizeof(files) / sizeof(*files); i++) {
            char path[1100];
            snprintf(path, sizeof(path), "%s/%sres/graphs/%s.graph", zox_repo_dir(), up, files[i]);
            zox_tst_check(load_nodegraph(world, 0, path), "[%s] isn't read", files[i]);
        }
        for (int i = 0; i <= zox_tst_poly_count; i++) {
            zox_tst_poly_made[i] = spawn_build(world, 0, i < zox_tst_poly_count ? zox_tst_poly_models[i].name : "desk wings=2", float3_zero, quaternion_identity);
        }
        return 0;
    }
    zox_tst_waiting = "the models, and the wrong one refused";
    byte done = zox_has(zox_tst_poly_made[zox_tst_poly_count], BuilderWaits);
    for (int i = 0; i < zox_tst_poly_count; i++) {
        done &= zox_has(zox_tst_poly_made[i], BuilderDone);
    }
    return done;
}

// how many triangles a build's or a piece's meshes have, and those of all placed with it
static int zox_tst_poly_triangles(ecs* world, entity e) {
    int triangles = 0;
    zox_each_child(world, e, zox_id(BuilderSection), section) {
        triangles += zox_get(section, MeshIndicies)->length / 3;
    }
    zox_each_child(world, e, zox_id(BuilderPiece), piece) {
        triangles += zox_tst_poly_triangles(world, piece);
    }
    return triangles;
}

void zox_tst_poly_graphs_check(ecs* world) {
    float3 sizes[zox_tst_poly_count];
    int triangles[zox_tst_poly_count];
    for (int i = 0; i < zox_tst_poly_count; i++) {
        const float3 is = zox_tst_poly_models[i].size;
        const char* name = zox_tst_poly_models[i].name;
        float3 low, high;
        zox_tst_check(builder_drawn_bounds(world, zox_tst_poly_made[i], &low, &high), "nothing of [%s] is drawn", name);
        sizes[i] = float3_sub(high, low);
        triangles[i] = zox_tst_poly_triangles(world, zox_tst_poly_made[i]);
        zox_log("[tst] [%s] is [%f %f %f], [%i] triangles", name, sizes[i].x, sizes[i].y, sizes[i].z, triangles[i]);
        zox_tst_check(triangles[i] > 100 && triangles[i] < 200000, "[%s] has [%i] triangles", name, triangles[i]);
        zox_tst_check(!is.x || float3_distance(is, sizes[i]) < 0.03f, "[%s] is [%f %f %f]", name, sizes[i].x, sizes[i].y, sizes[i].z);
        int errors = 0;
        const entity again = zox_new();
        errors = spawn_builder_graph_pieces(world, again, builder_graph_find(world, name), float3_zero, quaternion_identity, 0, 0);
        zox_tst_check(!errors, "[%i] nodes of [%s] went wrong", errors, name);
        zox_delete(again);
        const int flickers = builder_overlaps_said(world, builder_graph_find(world, name));
        zox_tst_check(!flickers, "[%i] faces of [%s] are on others", flickers, name);
    }
    // four layers with no candle: two layers higher and a candle lower, 0.154 and 0.136
    zox_tst_check(sizes[1].y > sizes[0].y && triangles[2] < triangles[0], "a cake's layers or cherries don't follow their values");
    zox_tst_check(sizes[4].x > sizes[3].x + 0.05f && triangles[4] > triangles[3], "a telephone's handset or buttons don't");
    zox_tst_check(triangles[7] < triangles[5], "a desk with no drawers has as many triangles");
    zox_tst_check(sizes[9].x < sizes[8].x - 0.1f && triangles[9] < triangles[8], "a keyboard isn't as wide as its keys");
    zox_tst_check(triangles[11] > triangles[10], "a portal gun has no more claws");
    zox_tst_check(triangles[19] < triangles[18], "a tree has no fewer leaves");
    zox_tst_check(fabsf(sizes[21].y - sizes[20].y - 1) < 0.01f, "a lamp a metre taller, by its wires, is [%f] taller", sizes[21].y - sizes[20].y);
    zox_tst_check(sizes[24].x < sizes[23].x - 3, "a courtyard isn't as wide as its size");
    zox_tst_check(sizes[36].z > sizes[35].z + 0.3f, "a wall's panel isn't further out");
    zox_tst_check(sizes[40].z < sizes[39].z - 1, "a bridge that's off reaches as far");
    zox_tst_check(triangles[42] < triangles[41], "a workstation with one screen has as many triangles");
    zox_tst_check(!zox_has(zox_tst_poly_made[zox_tst_poly_count], BuilderDone), "a desk with wings is built");
    for (int i = 0; i <= zox_tst_poly_count; i++) {
        zox_delete(zox_tst_poly_made[i]);
    }
}
