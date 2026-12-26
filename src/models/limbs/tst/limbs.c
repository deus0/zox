// tst: model_limbs, a graph of limbs and clumps (models/limbs) run on 3 models, two of one seed
//  - the same seed the same voxels and pieces, another seed others
//  - every limb starts on the piece it grows from, every clump holds its limb's end: the model's one piece, no voxel loose
//  - run: bash bsh/tst.sh model_limbs
#define zox_tst_grown_count 3
static entity zox_tst_grown_models[zox_tst_grown_count];

static entity zox_tst_grown_graph(ecs* world, entity holder) {
    const LimbsLook trunk = { .length = { 0.4f, 0.55f }, .radius = 0.05f, .tip = 0.5f, .flare = 0.4f, .spread = { 0, 10 },
        .wander = 0.1f, .bark = 1, .pieces = 3, .bones = 1 };
    const LimbsLook branches = { .count = { 3, 6 }, .length = { 0.4f, 0.6f }, .radius = 0.6f, .tip = 0.5f, .from = { 0.4f, 1 },
        .spread = { 40, 70 }, .spread_vary = 10, .rise = 0.1f, .wander = 0.1f, .pieces = 2 };
    const entity graph = spawn_model_graph(world, holder, "tst limbs", 0);
    entity last = graph;
    block_graph_node_set(world, &last, zox_id(ModelShadesNode), (byte3) { 1 });
    const entity first = block_graph_limbs(world, &last, 0, &trunk);
    const entity ends = block_graph_limbs(world, &last, first, &branches);
    block_graph_clumps(world, &last, ends, (float2) { 0.08f, 0.12f }, 0.4f, 0.8f);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

byte zox_tst_model_limbs_ready(ecs* world) {
    if (!zox_valid(prefab_node_model)) {
        return 0;
    }
    if (!zox_tst_grown_models[0]) {
        const entity holder = zox_new();
        const entity graph = zox_tst_grown_graph(world, holder);
        for (int i = 0; i < zox_tst_grown_count; i++) {
            zox_tst_grown_models[i] = spawn_model_lods_generated(world, holder, "tst_limbs", graph, color_white, 6, i < 2 ? 5 : 6);
        }
        return 0;
    }
    zox_tst_waiting = "the models generated";
    byte done = 1;
    for (int i = 0; i < zox_tst_grown_count; i++) {
        done &= !zox_has(zox_tst_grown_models[i], Generating);
    }
    return done;
}

static byte* zox_tst_grown_voxels(ecs* world, entity model, int length) {
    byte* grid = malloc(length * length * length);
    for (int z = 0; z < length; z++) for (int y = 0; y < length; y++) for (int x = 0; x < length; x++) {
        grid[(z * length + y) * length + x] = getv_VoxelNode(zox_get(model, VoxelNode), zox_getv(model, NodeDepth), (byte3) { x, y, z });
    }
    return grid;
}

void zox_tst_model_limbs_check(ecs* world) {
    const int length = octree_size(zox_getv(zox_tst_grown_models[0], NodeDepth)), cells = length * length * length;
    byte* grids[zox_tst_grown_count];
    for (int i = 0; i < zox_tst_grown_count; i++) {
        grids[i] = zox_tst_grown_voxels(world, zox_tst_grown_models[i], length);
    }
    zox_tst_check(!memcmp(grids[0], grids[1], cells), "two models of one seed have other voxels");
    zox_tst_check(memcmp(grids[0], grids[2], cells), "two seeds have the same voxels");
    for (int i = 0; i < zox_tst_grown_count; i++) {
        const ModelLimbs* limbs = zox_get(zox_tst_grown_models[i], ModelLimbs);
        // its last pins too: a node has more than its step keeps (node_step_inputs)
        zox_tst_check(limbs->length > 3 && limbs->value[0].count == 3 && limbs->value[3].count == 2, "its trunk is [%i] pieces, not 3",
            limbs->value[0].count);
        const CombineBones* bones = zox_get(zox_tst_grown_models[i], CombineBones);
        zox_tst_check(limbs->length > 3 && bones->length == limbs->length, "model [%i] has [%i] pieces, [%i] bones", i,
            limbs->length, bones->length);
        for (int j = 1; j < limbs->length; j++) {
            const ModelLimb* limb = &limbs->value[j];
            const ModelLimb* parent = &limbs->value[limb->parent];
            const float3 line = float3_sub(parent->to, parent->from), off = float3_sub(limb->from, parent->from);
            const float along = clampf(float3_dot(off, line) / float3_dot(line, line), 0, 1);
            const float apart = float3_length(float3_sub(off, float3_scale(line, along)));
            zox_tst_check(limb->parent < j && apart < 0.01f, "piece [%i] starts [%f] voxels off its parent [%i]", j, apart, limb->parent);
        }
        int solid = 0, largest = 0;
        for (int j = 0; j < cells; j++) {
            solid += grids[i][j] = grids[i][j] != 0;
        }
        wfc_clusters pieces = wfc_find_clusters((wfc_sample) { grids[i], int3_single(length) }, 0);
        for (int j = 0; j < pieces.count; j++) {
            largest = int_max(largest, pieces.items[j].volume);
        }
        wfc_free_clusters(&pieces);
        zox_tst_check(solid && largest == solid, "[%i] of model [%i]'s [%i] voxels aren't joined to it", solid - largest, i, solid);
        free(grids[i]);
    }
}
