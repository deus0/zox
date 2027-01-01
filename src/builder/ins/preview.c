// A build's graph previewed (add_node_preview, the editor's graph view): run with nothing spawned, each of its own steps a NodeSnapshot with a
//  picture of what it made (fun/preview.c), and one of all it places. Another file's graph in it is one step

// an editor previews a copy of the graph it edits (clone_nodegraph_for_preview): no build finds that by its name, nor is its file watched
static void builder_preview_copy(ecs* world, entity graph) {
    const entity first = zox_get_link(world, graph, NodeLink);
    if (!zox_valid(first) || !zox_get_link(world, first, NodePreviewOriginalLink)) {
        return;
    }
    zox_remove(graph, BuilderGraph);
    for (entity node = first; zox_valid(node); node = zox_get_link(world, node, NodeLink)) {
        const entity inner = zox_get_link(world, node, NodeGraphLink);
        if (zox_valid(inner)) {
            builder_preview_copy(world, inner);
        }
    }
}

static void builder_preview_run(ecs* world, entity e, entity graph) {
    builder_run run = { .world = world, .name = zox_get(graph, ZoxName)->value, .at = builder_place_none, .preview = e,
        .seed = zox_has(graph, Seed) ? zox_getv(graph, Seed) : 0 };
    builder_graph_steps(&run, graph, builder_place_none, NULL);
    if (run.pieces_count) {
        builder_picture p = builder_picture_new();
        builder_picture_pieces(&p, &run, 0);
        builder_picture_spawn(world, e, &p);
    }
    builder_run_free(&run);
}

// once what its nodes name is linked and its stack's there. A name of nothing there is refused by its step: the others still show
static void builder_preview_wait(ecs* world, entity e, entity graph) {
    const char* missing = "";
    if (!zox_valid(e) || !zox_valid(graph)) {
        return;
    }
    if (!builder_graph_ready(world, graph, &missing) && !missing[0]) {
        delay_event2(world, &builder_preview_wait, e, graph, 0);
        return;
    }
    if (zox_has(graph, GraphStack)) {
        builder_preview_run(world, e, graph);
    }
    zox_remove(e, Generating);
}

entity spawn_builder_preview(ecs* world, entity graph, entity holder, lint seed) {
    (void) seed;        // a build's values are rolled as its file's read
    if (!zox_valid(graph) || !zox_has(graph, BuilderGraph)) {
        return 0;
    }
    builder_preview_copy(world, graph);
    const entity e = zox_new();
    zox_add(e, StackSnapshots);
    zox_add(e, Generating);
    if (holder) {
        zox_set_parent_non_fragment(world, e, holder);
    }
    delay_event2(world, &builder_preview_wait, e, graph, 0);
    return e;
}
