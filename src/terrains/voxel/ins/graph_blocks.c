// a realm's blocks made whole by a model graph, a block a side, stood facing their placer: a game's from its code, and one for each
//  block file of res/graphs (models' io/lines.c)

typedef struct {
    entity graph;
    const char* name;
} NamedGraph;

// a block of graph's model, its colours its model's own (model_run_set), light passing it
entity spawn_realm_block_graph(ecs* world, entity realm, lint seed, const char* name, color fill, entity model) {
    const byte depth = block_model_depth();
    const entity e = spawn_realm_block_model(world, realm, seed, name, fill, 1, depth, model, model, direction_front);
    zox_add(e, BlockFacing);
    zox_setv(e, BlockLightPass, 1);
    return e;
}

// realm's colours for graph's picks (its variables' ValueLink) set on model
void set_model_graph_picks(ecs* world, entity realm, entity graph, entity model) {
    entity variables[node_variables_max];
    const uint count = zox_get_children_by_id(world, graph, variables, node_variables_max, zox_id(NodeVariable));
    for (uint i = 0; i < count; i++) {
        const entity pick = zox_get_link(world, variables[i], ValueLink);
        if (pick && zox_has(pick, ColorPick)) {
            model_run_set(world, model, graph, zox_get(variables[i], ZoxName)->value, zox_id(ColorValue),
                (StackData) { .c = find_color_like(world, realm, pick, color_white) });
        }
    }
}

// the effect a loaded graph's sound was made from, NULL if it has none
static const SoundEffect* graph_block_sound(ecs* world, entity sound, const SoundEffect* const* sounds, int count) {
    for (int i = 0; zox_valid(sound) && i < count; i++) {
        if (!strcmp(zox_get(sound, SoundEffectData)->value.name, sounds[i]->name)) {
            return sounds[i];
        }
    }
    return NULL;
}

// a block of realm as its file says (BlockGraph), its seed its name's
entity spawn_realm_graph_block(ecs* world, entity realm, lint realm_seed, entity graph) {
    const char* name = zox_get(graph, ZoxName)->value;
    const lint seed = seed_of(realm_seed, name, 0);
    const entity pick = zox_get_link(world, graph, ValueLink), kind = zox_get_link(world, graph, BlockKindLink);
    const color fill = pick ? vary_color(find_color_like(world, realm, pick, color_white), seed, 0.5f) : color_white;
    const entity model = spawn_model_lods_generated(world, realm, name, graph, fill, block_model_depth(), seed);
    set_model_graph_picks(world, realm, graph, model);
    const entity e = spawn_realm_block_graph(world, realm, seed, name, fill, model);
    if (kind) {
        zox_add_id(e, kind);
    }
    if (zox_has(graph, BlockDecor)) {
        zox_add(e, BlockDecor);
    }
    if (zox_has(graph, BlockHealth)) {
        zox_setv(e, BlockHealth, zox_getv(graph, BlockHealth));
    }
    if (zox_has(graph, BlockLight)) {
        zox_setv(e, BlockLight, zox_getv(graph, BlockLight));
    }
    const SoundEffect* hit = graph_block_sound(world, zox_get_link(world, graph, HitSoundLink), hit_sounds, hit_sounds_count);
    const SoundEffect* smash = graph_block_sound(world, zox_get_link(world, graph, BreakSoundLink), break_sounds, break_sounds_count);
    if (hit) {
        link_hit_sound(world, e, realm, hit);
    }
    if (smash) {
        zox_add(e, BlockSmash);
        link_break_sound(world, e, realm, smash);
    }
    return e;
}

static int graph_block_order(const void* a, const void* b) {
    return strcmp(((const NamedGraph*) a)->name, ((const NamedGraph*) b)->name);
}

// a block for each block file, by name: a block's index is its place, the same whatever order a folder is read in
void spawn_realm_graph_blocks(ecs* world, entity realm, lint realm_seed) {
    entity_array_d* files = zox_each_collect(world, zox_id(GraphFile));
    NamedGraph* graphs = malloc(int_max(1, files->size) * sizeof(NamedGraph));
    int count = 0;
    for (size_t i = 0; i < files->size; i++) {
        const entity graph = zox_get_link(world, files->data[i], AssetLink);
        if (zox_valid(graph) && zox_has(graph, BlockGraph)) {
            graphs[count++] = (NamedGraph) { graph, zox_get(graph, ZoxName)->value };
        }
    }
    qsort(graphs, count, sizeof(NamedGraph), graph_block_order);
    for (int i = 0; i < count; i++) {
        spawn_realm_graph_block(world, realm, realm_seed, graphs[i].graph);
    }
    free(graphs);
    dispose_entity_array_d(files);
}
