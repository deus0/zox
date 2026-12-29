// tst: block_models_first, a realm's block's model queued behind others is made before them: the land's tilemap waits for
//  its blocks' faces, every chunk's mesh for the tilemap, no chunk waits for an item's model
//  - swords for the others, bare, each a run of the same graph; the block's asked for last
//  - told by an observer as each is made, so in one frame or many it's the same
//  - run: bash bsh/tst.sh block_models_first
#define zox_tst_bmf_others 8
static entity zox_tst_bmf_holder, zox_tst_bmf_models[zox_tst_bmf_others + 1];
static int zox_tst_bmf_left = -1;       // others still to make as the block's was made

static void zox_tst_bmf_made(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        if (it->entities[i] != zox_tst_bmf_models[zox_tst_bmf_others]) {
            continue;
        }
        zox_tst_bmf_left = 0;
        for (int j = 0; j < zox_tst_bmf_others; j++) {
            zox_tst_bmf_left += zox_has(zox_tst_bmf_models[j], Generating);
        }
    }
}

static byte zox_tst_block_models_first_ready(ecs* world) {
    static int step;
    if (!step) {
        if (!zox_valid(prefab_node_model)) {
            return 0;
        }
        zox_observer(zox_tst_bmf_made, EcsOnRemove, [none] core.Generating, [none] blocks.BlockFacesModel);
        zox_defer_begin();     // made in a system, as a realm's are
        const entity holder = zox_new();
        const entity graph = spawn_model_nodegraph_sword(world, holder, 20, 4, 10, 6, color_red, color_green, color_blue);
        for (int i = 0; i <= zox_tst_bmf_others; i++) {
            zox_tst_bmf_models[i] = spawn_vox_lods(world, holder, "tst_model", nodegraph_max_depth, NULL);
            model_graph_run(world, graph, zox_tst_bmf_models[i]);
        }
        spawn_realm_block_solid(world, prefab_block, holder, 1, "tst_block", color_red, zox_tst_bmf_models[zox_tst_bmf_others], 0);
        zox_defer_end();
        zox_tst_bmf_holder = holder;
        step++;
        return 0;
    }
    zox_tst_waiting = "the block's model made";
    return zox_tst_bmf_left >= 0;
}

static void zox_tst_block_models_first_check(ecs* world) {
    zox_tst_check(zox_tst_bmf_left == zox_tst_bmf_others, "[%i] of [%i] others were made before the block's model",
        zox_tst_bmf_others - zox_tst_bmf_left, zox_tst_bmf_others);
    zox_delete(zox_tst_bmf_holder);
}
