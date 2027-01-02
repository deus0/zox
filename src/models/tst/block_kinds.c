// tst: block_kinds, each kind of block node has its step on its tag (ModelNodeStep, sys/block_kinds.c), and those no block of the
//  engine's has do it: tone, creepers, bones, decay, toss
//  - a graph each: shades, noise over the cube (creepers: an empty one; decay: bones in it), the node, the end
//  - a model of each isn't the one without it, and is the same again by the same seed
//  - run: bash bsh/tst.sh block_kinds
#define zox_tst_block_kinds_count 5
#define zox_tst_block_kinds_depth 4
// by kind: with it, with it again, without it
static entity zox_tst_block_kinds_models[zox_tst_block_kinds_count][3];

static entity zox_tst_block_kinds_graph(ecs* world, entity holder, entity kind, byte add) {
    const entity first = spawn_node_model(world, prefab_node_model, zox_id(ModelShadesNode));
    entity last = first;
    if (add && kind == zox_id(ModelToneNode)) {     // a colour more: the noise after it has it
        last = block_graph_add(world, &last, kind);
        const float light = -0.4f;
        spawn_node_model_input_byte(world, last, zox_id(PinA), "of", 1);
        spawn_node_model_input(world, last, zox_id(PinLight), "light", zox_id(FloatValue), &light);
    }
    if (kind != zox_id(ModelCreepersNode)) {
        last = block_graph_add(world, &last, zox_id(ModelNoiseNode));
    }
    if (kind == zox_id(ModelDecayNode)) {       // flesh on bones
        const entity bones = spawn_node_model_bones_default(world);
        new_link_single_node(world, last, bones);
        last = bones;
    }
    if (add && kind != zox_id(ModelToneNode)) {
        last = block_graph_add(world, &last, kind);
        if (kind == zox_id(ModelDecayNode) || kind == zox_id(ModelTossNode)) {
            spawn_node_model_input_byte(world, last, zox_id(PinA), "amount", kind == zox_id(ModelTossNode) ? 2 : 60);
        }
    }
    new_link_single_node(world, last, spawn_node_model_end(world));
    return spawn_model_graph(world, holder, "tst_block_kinds", first);
}

static byte zox_tst_block_kinds_ready(ecs* world) {
    if (!zox_tst_block_kinds_models[0][0]) {
        const entity kinds[] = { zox_id(ModelToneNode), zox_id(ModelCreepersNode), zox_id(ModelBonesNode), zox_id(ModelDecayNode), zox_id(ModelTossNode) };
        const entity holder = zox_new();
        for (int i = 0; i < zox_tst_block_kinds_count; i++) {
            for (int j = 0; j < 3; j++) {
                const entity e = spawn_vox_generated_invisible(world, prefab_vox_generated, (color) { 160, 40, 40, 255 });
                zox_setv(e, NodeDepth, zox_tst_block_kinds_depth);
                zox_setv(e, ChunkSize, int3_single(octree_size(zox_tst_block_kinds_depth)));
                zox_setv(e, Seed, 77 + i);
                zox_setv(e, VoxUniqueColors, 8);
                zox_setv(e, VoxColorRange, 0.1f);
                set_block_vox_graph(world, e, zox_tst_block_kinds_graph(world, holder, kinds[i], j != 2));
                zox_tst_block_kinds_models[i][j] = e;
            }
        }
        return 0;
    }
    zox_tst_waiting = "the kinds' models";
    for (int i = 0; i < zox_tst_block_kinds_count * 3; i++) {
        if (zox_has(zox_tst_block_kinds_models[i / 3][i % 3], Generating)) {
            return 0;
        }
    }
    return 1;
}

static void zox_tst_block_kinds_check(ecs* world) {
    const char* names[] = { "tone", "creepers", "bones", "decay", "toss" };
    for (int i = 0; i < zox_tst_block_kinds_count; i++) {
        const entity* models = zox_tst_block_kinds_models[i];
        int solid;
        const int again = zox_tst_block_vox_diff(world, models[0], models[1], &solid);
        const int without = zox_tst_block_vox_diff(world, models[0], models[2], &solid);
        zox_log("[tst] [metric] block_kinds [%s] [%i] solid voxels, [%i] not as without it", names[i], solid, without);
        zox_tst_check(!again, "[%s] [%i] voxels differ from another of the same seed", names[i], again);
        zox_tst_check(without > 0, "[%s] did nothing", names[i]);
    }
    const entity kinds[] = { zox_id(ModelShadesNode), zox_id(ModelRampNode), zox_id(ModelTintNode), zox_id(ModelToneNode), zox_id(ModelSwatchNode),
        zox_id(ModelBlockBoxNode), zox_id(ModelVoronoiNode), zox_id(ModelNoiseNode), zox_id(ModelErodeNode), zox_id(ModelFieldNode),
        zox_id(ModelLayerNode), zox_id(ModelBorderNode), zox_id(ModelStrataNode), zox_id(ModelPebblesNode), zox_id(ModelRootsNode),
        zox_id(ModelSunNode), zox_id(ModelGrainNode), zox_id(ModelVeinsNode), zox_id(ModelTuftsNode), zox_id(ModelCreepersNode),
        zox_id(ModelBonesNode), zox_id(ModelDecayNode), zox_id(ModelTossNode), zox_id(ModelRubbleNode), zox_id(ModelFallNode),
        zox_id(ModelGrowthRingsNode), zox_id(ModelBarkNode), zox_id(ModelOutlineNode) };
    for (size_t i = 0; i < sizeof(kinds) / sizeof(*kinds); i++) {
        zox_tst_check(zox_has(kinds[i], ModelNodeStep), "[%s] has no step on its tag", zox_get_name(kinds[i]));
    }
}
