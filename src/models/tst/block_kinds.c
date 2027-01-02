// tst: block_kinds, every kind of block node (nod/) has its step on its tag and does it
//  - a graph each: shades, what the kind needs there, the kind, the end. Beside it the same graph without the kind
//  - a model of each isn't the one without it, and is the same again by the same seed
//  - a kind with no case here fails: a new one is tried too
//  - run: bash bsh/tst.sh block_kinds
#define zox_tst_block_kinds_most 64
#define zox_tst_block_kinds_depth 4
// what's there before the kind
typedef enum {
    zox_tst_block_empty,
    zox_tst_block_palette,      // nothing yet, noise after it in its colours
    zox_tst_block_edges,        // nothing yet, voronoi after it, the dark between its regions
    zox_tst_block_full,         // noise over the cube
    zox_tst_block_bones,        // that, bones in it
    zox_tst_block_holes,        // that, its sides eaten
    zox_tst_block_layers,       // that, a layer of other shades on top
} zox_tst_block_base;

typedef struct {
    entity* kind;
    zox_tst_block_base base;
    entity* role;               // a byte of its own on this input, NULL none
    byte value;
} zox_tst_block_kind;

// by case: with it, with it again, without it
static entity zox_tst_block_kinds_models[zox_tst_block_kinds_most][3];

static const zox_tst_block_kind* zox_tst_block_kinds_cases(int* count) {
    static const zox_tst_block_kind cases[] = {
        { &zox_id(ModelShadesNode), zox_tst_block_palette, &zox_id(PinB), 1 },      // of its second colour
        { &zox_id(ModelDarkNode), zox_tst_block_edges },
        { &zox_id(ModelRampNode), zox_tst_block_palette, &zox_id(PinA), 5 },
        { &zox_id(ModelTintNode), zox_tst_block_palette },
        { &zox_id(ModelToneNode), zox_tst_block_palette, &zox_id(PinA), 1 },
        { &zox_id(ModelSwatchNode), zox_tst_block_palette },
        { &zox_id(ModelHueNode), zox_tst_block_full },
        { &zox_id(ModelBlockBoxNode), zox_tst_block_empty, &zox_id(PinA), 1 },
        { &zox_id(ModelVoronoiNode), zox_tst_block_empty, &zox_id(PinA), 16 },
        { &zox_id(ModelNoiseNode), zox_tst_block_empty },
        { &zox_id(ModelFieldNode), zox_tst_block_empty },
        { &zox_id(ModelLayerNode), zox_tst_block_empty },
        { &zox_id(ModelCellsNode), zox_tst_block_empty },
        { &zox_id(ModelMotifNode), zox_tst_block_empty },
        { &zox_id(ModelGrowthRingsNode), zox_tst_block_empty },
        { &zox_id(ModelRingsNode), zox_tst_block_empty },
        { &zox_id(ModelBandNode), zox_tst_block_empty },
        { &zox_id(ModelBorderNode), zox_tst_block_layers },
        { &zox_id(ModelStrataNode), zox_tst_block_full },
        { &zox_id(ModelSunNode), zox_tst_block_full },
        { &zox_id(ModelGrainNode), zox_tst_block_full },
        { &zox_id(ModelVeinsNode), zox_tst_block_full },
        { &zox_id(ModelPebblesNode), zox_tst_block_full, &zox_id(PinA), 10 },
        { &zox_id(ModelRootsNode), zox_tst_block_full, &zox_id(PinA), 3 },
        { &zox_id(ModelBarkNode), zox_tst_block_full },
        { &zox_id(ModelOutlineNode), zox_tst_block_full },
        { &zox_id(ModelTuftsNode), zox_tst_block_empty },
        { &zox_id(ModelCreepersNode), zox_tst_block_empty },
        { &zox_id(ModelStemsNode), zox_tst_block_empty },
        { &zox_id(ModelRubbleNode), zox_tst_block_empty },
        { &zox_id(ModelErodeNode), zox_tst_block_full },
        { &zox_id(ModelFallNode), zox_tst_block_holes },
        { &zox_id(ModelBonesNode), zox_tst_block_full },
        { &zox_id(ModelDecayNode), zox_tst_block_bones, &zox_id(PinA), 60 },
        { &zox_id(ModelTossNode), zox_tst_block_full, &zox_id(PinA), 2 },
    };
    *count = sizeof(cases) / sizeof(*cases);
    return cases;
}

static entity zox_tst_block_kinds_add(ecs* world, entity* last, const zox_tst_block_kind* c) {
    const entity e = block_graph_add(world, last, *c->kind);
    if (c->role) {
        spawn_node_model_input_byte(world, e, *c->role, "value", c->value);
    }
    if (*c->kind == zox_id(ModelBlockBoxNode)) {
        zox_setv(e, Shape3Position, ((byte3) { 2, 2, 2 }));
        zox_setv(e, Shape3Size, ((byte3) { 8, 8, 8 }));
    } else if (*c->kind == zox_id(ModelMotifNode)) {
        zox_setv(e, NodeMotif, ((BlockMotif) { motif_cobbles, 100, 50, 74, 20, 12, 0, 5, 1 }));
    }
    return e;
}

static entity zox_tst_block_kinds_graph(ecs* world, entity holder, const zox_tst_block_kind* c, byte with) {
    entity last = 0;
    const entity first = block_graph_add(world, &last, zox_id(ModelShadesNode));
    const byte begins = c->base == zox_tst_block_palette || c->base == zox_tst_block_edges;
    if (with && begins) {
        zox_tst_block_kinds_add(world, &last, c);
    }
    if (c->base == zox_tst_block_edges) {
        const zox_tst_block_kind regions = { &zox_id(ModelVoronoiNode), 0, &zox_id(PinA), 16 };
        zox_tst_block_kinds_add(world, &last, &regions);
    } else if (c->base != zox_tst_block_empty) {
        block_graph_add(world, &last, zox_id(ModelNoiseNode));
    }
    if (c->base == zox_tst_block_bones) {
        const entity bones = spawn_node_model_bones_default(world);
        new_link_single_node(world, last, bones);
        last = bones;
    } else if (c->base == zox_tst_block_holes) {
        block_graph_add(world, &last, zox_id(ModelErodeNode));
    } else if (c->base == zox_tst_block_layers) {
        const zox_tst_block_kind second = { &zox_id(ModelShadesNode), 0, &zox_id(PinB), 1 };
        zox_tst_block_kinds_add(world, &last, &second);
        block_graph_add(world, &last, zox_id(ModelLayerNode));
    }
    if (with && !begins) {
        zox_tst_block_kinds_add(world, &last, c);
    }
    new_link_single_node(world, last, spawn_node_model_end(world));
    return spawn_model_graph(world, holder, "tst_block_kinds", first);
}

static byte zox_tst_block_kinds_ready(ecs* world) {
    int count;
    const zox_tst_block_kind* cases = zox_tst_block_kinds_cases(&count);
    if (!zox_tst_block_kinds_models[0][0]) {
        const entity holder = zox_new();
        for (int i = 0; i < count * 3; i++) {
            const entity e = spawn_vox_generated_invisible(world, prefab_vox_generated, (color) { 160, 40, 40, 255 });
            zox_setv(e, NodeDepth, zox_tst_block_kinds_depth);
            zox_setv(e, ChunkSize, int3_single(octree_size(zox_tst_block_kinds_depth)));
            zox_setv(e, Seed, 77 + i / 3);
            zox_setv(e, VoxUniqueColors, 8);
            zox_setv(e, VoxColorRange, 0.2f);
            zox_setv(e, SecondaryColor, ((color) { 40, 90, 160, 255 }));
            set_block_vox_graph(world, e, zox_tst_block_kinds_graph(world, holder, &cases[i / 3], i % 3 != 2));
            zox_tst_block_kinds_models[i / 3][i % 3] = e;
        }
        return 0;
    }
    zox_tst_waiting = "the kinds' models";
    for (int i = 0; i < count * 3; i++) {
        if (zox_has(zox_tst_block_kinds_models[i / 3][i % 3], Generating)) {
            return 0;
        }
    }
    return 1;
}

static void zox_tst_block_kinds_check(ecs* world) {
    int count, drawn = 0;
    const zox_tst_block_kind* cases = zox_tst_block_kinds_cases(&count);
    for (int i = 0; i < count; i++) {
        const entity* models = zox_tst_block_kinds_models[i];
        const char* name = zox_get_name(*cases[i].kind);
        int solid;
        const int again = zox_tst_block_vox_diff(world, models[0], models[1], &solid);
        const int without = zox_tst_block_vox_diff(world, models[0], models[2], &solid);
        zox_log("[tst] [metric] block_kinds [%s] [%i] solid voxels, [%i] not as without it", name, solid, without);
        zox_tst_check(zox_has(*cases[i].kind, ModelNodeStep), "[%s] has no step on its tag", name);
        zox_tst_check(!again, "[%s] [%i] voxels differ from another of the same seed", name, again);
        zox_tst_check(without > 0, "[%s] did nothing", name);
        drawn += zox_has(*cases[i].kind, ModelNodeStep);
    }
    const int steps = zox_count_types(ModelNodeStep);
    zox_tst_check(steps == drawn, "[%i] kinds have a step, [%i] of them are tried here", steps, drawn);
}
