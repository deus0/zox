// clothes from the item files of res/graphs (models' io/lines.c), each made round the body that wears it (models/wear)

// the graph of an item file by its name, 0 if there's none
entity find_item_graph(ecs* world, const char* name) {
    int count;
    NamedGraph* graphs = collect_graph_files(world, zox_id(ItemGraph), &count);
    entity found = 0;
    for (int i = 0; i < count && !found; i++) {
        found = strcmp(graphs[i].name, name) ? 0 : graphs[i].graph;
    }
    free(graphs);
    return found;
}

// an item of graph, its fill (its tints') and its colours by their labels the realm's picks but for those given. shape: another's, it has the cloth of that and its own colours (its
//  graph the same); out_model: its own
entity spawn_realm_cloth(ecs* world, entity realm, lint seed, const char* name, byte slot, entity graph, const color* fill, const GraphColor* colors, byte count,
    entity shape, entity* out_model)
{
    entity model = 0;
    const entity e = spawn_realm_item_wear(world, realm, seed, name, slot, graph, shape, &model);
    const entity pick = zox_get_link(world, graph, ValueLink);
    if (fill || pick) {
        zox_setv(model, Color, fill ? *fill : find_color_like(world, realm, pick, color_white));
    }
    set_model_graph_picks(world, realm, graph, model, colors, count);
    if (out_model) {
        *out_model = model;
    }
    return e;
}
