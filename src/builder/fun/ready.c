// a build's graph by its name, not one that's in another
entity builder_graph_find(ecs* world, const char* name) {
    entity_array_d* graphs = zox_each_collect(world, zox_id(BuilderGraph));
    entity found = 0;
    for (size_t i = 0; i < graphs->size; i++) {
        const entity graph = graphs->data[i], parent = zox_get_parent(world, graph);
        const byte inner = zox_valid(parent) && zox_has(parent, BuilderGraph);
        found = !inner && zox_has(graph, NodeGraph) && !strcmp(zox_get(graph, ZoxName)->value, name) ? graph : found;
    }
    dispose_entity_array_d(graphs);
    return found;
}

// a texture by what a build calls it, with what it's for before that or not: shell:painted
entity builder_texture_find(ecs* world, const char* name) {
    const char* designed = strchr(name, ':');
    return find_texture_graph(world, designed ? designed + 1 : name);
}

// a texture's graph, and all a realm may have in its place, with room for what's drawn of them
static void builder_textures_ready(ecs* world, entity node, entity designed) {
    const TextureFor purpose = builder_texture_purpose(world, node);
    entity_array_d* graphs = zox_each_collect(world, zox_id(TextureFor));
    int others = 0;
    for (size_t i = 0; i < graphs->size; i++) {
        const entity graph = graphs->data[i];
        const byte is = purpose.value[0] && !strcmp(zox_get(graph, TextureFor)->value, purpose.value);
        others += is;
        if (is && graph != designed && !zox_has(graph, BuilderTextures)) {
            zox_set(graph, BuilderTextures, { .count = 0 });
        }
    }
    dispose_entity_array_d(graphs);
    if (purpose.value[0] && !others) {
        zox_logw("[build] no texture is for [%s]: there's no file with for=%s", purpose.value, purpose.value);
    }
    if (!zox_has(designed, BuilderTextures)) {
        zox_set(designed, BuilderTextures, { .count = 0 });
    }
}

// a node's from= linked to what it names (ValueLink), to be read from the next frame: 0 if it isn't yet, there or linked. missing: a name of nothing there
static byte builder_called_ready(ecs* world, entity node, const char** missing) {
    const entity kind = node_kind(world, node), pin = find_node_pin(world, node, zox_id(NodeInput), zox_id(PinCalled));
    if (!pin || !zox_has(kind, BuilderKind) || !zox_get(kind, BuilderKind)->find || zox_valid(zox_get_link(world, pin, ValueLink))) {
        return 1;
    }
    const char* name = zox_get(pin, TextValue)->value;
    const entity found = zox_get(kind, BuilderKind)->find(world, name);
    if (found) {
        zox_link(world, pin, ValueLink, found);
        if (zox_has(node, BuilderTextureNode)) {
            builder_textures_ready(world, node, found);
        }
    } else {
        *missing = name;
    }
    return 0;
}

// what a node's colour is for linked to its role (ValueLink), to be read from the next frame: 0 if it's linked now. None called that: its own colour stays, and it's said
static byte builder_role_ready(ecs* world, entity node) {
    const entity pin = find_node_pin(world, node, zox_id(NodeInput), zox_id(PinColorRole));
    if (!pin || zox_valid(zox_get_link(world, pin, ValueLink))) {
        return 1;
    }
    const char* name = zox_get(pin, TextValue)->value;
    const entity role = find_color_role(world, name);
    if (role) {
        zox_link(world, pin, ValueLink, role);
    } else {
        zox_logw("[build] no colour is for [%s]: there's no role nor pick called that", name);
    }
    return !role;
}

// whether all it needs is there, a graph with no stack to run given it for the next frame. missing: a name in it of nothing there is
static byte builder_graph_ready(ecs* world, entity graph, const char** missing) {
    byte ready = zox_has(graph, GraphStack);
    if (!ready) {
        zox_add(graph, GraphStack);
    }
    for (entity node = zox_get_link(world, graph, NodeLink); zox_valid(node); node = zox_get_link(world, node, NodeLink)) {
        const entity inner = zox_get_link(world, node, NodeGraphLink);
        ready &= !zox_valid(inner) || builder_graph_ready(world, inner, missing);
        ready &= builder_called_ready(world, node, missing);
        ready &= builder_role_ready(world, node);
    }
    return ready;
}

// a name with values after it ("cake layers=3"): another of the first word's graph, read for who once that is there
static void builder_graph_vary(ecs* world, entity who, const char* name) {
    char called[64];
    const char* words = strchr(name, ' ');
    snprintf(called, sizeof(called), "%.*s", words ? (int) (words - name) : 0, name);
    const entity graph = words ? builder_graph_find(world, called) : 0;
    if (!graph || zox_has(who, BuilderWrong)) {
        return;
    }
    const byte fits = strlen(name) < ZoxName_length;    // cut short it would never be found
    if (!fits) {
        zox_loge("[build] [%s] is too long a name, [%i] letters at most", name, (int) ZoxName_length - 1);
    }
    if (!fits || !load_nodegraph_given(world, graph, words + 1, name)) {
        zox_add(who, BuilderWaits);
        zox_add(who, BuilderWrong);     // said once, and not tried again
    }
}

// whether a build of a name can be made: its graph's file is read and every graph in it, a texture's too. who waits says so once
byte builder_ready(ecs* world, entity who, const char* name) {
    const entity graph = builder_graph_find(world, name);
    if (!graph && strchr(name, ' ')) {
        builder_graph_vary(world, who, name);
        return 0;
    }
    const char* missing = graph ? "" : name;
    const byte ready = graph && builder_graph_ready(world, graph, &missing);
    if (missing[0] && !zox_has(who, BuilderWaits)) {
        zox_logw("[build] [%s] waits for [%s], there's nothing called that", name, missing);
        zox_add(who, BuilderWaits);
    }
    return ready;
}
