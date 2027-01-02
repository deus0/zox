// model made by graph (a model graph): its run on it (ModelRun) from its first step, its stack's steps run in order
//  (sys/stack.c); Generating while it runs, its voxels and ChunkSize not done (bodies wait). A run on it already
//  starts again
//  - its graph kept (NodeGraphLink): run again at another depth (ins/refine.c)
void model_graph_run_shape(ecs* world, entity graph, entity model, entity shape) {
    if (!zox_valid(model) || !zox_valid(graph)) {
        zox_loge("[model_graph_run] invalid model [%s] or graph [%s]", zox_getn(model), zox_getn(graph));
        return;
    }
    if (!zox_has(graph, GraphStack)) {
        zox_add(graph, GraphStack);     // a loaded graph's (not saved)
    }
    zox_link(world, model, NodeGraphLink, graph);
    if (shape) {
        zox_link(world, model, ShapeModelLink, shape);
    }
    zox_set(model, ModelRun, { .graph = graph, .shape = shape });
    if (zox_has(model, ModelRunShapes)) {
        resize_ModelRunShapes(zox_getm(model, ModelRunShapes), 0);
        resize_ModelRunLevels(zox_getm(model, ModelRunLevels), 0);
    } else {
        zox_add(model, ModelRunShapes);
        zox_add(model, ModelRunLevels);
    }
    zox_add(model, Generating);
}

void model_graph_run(ecs* world, entity graph, entity model) {
    model_graph_run_shape(world, graph, model, 0);
}

// vox made by its kind's graph (its process adds Generating, its end node removes it)
void set_block_vox_graph(ecs* world, entity vox, entity graph) {
    if (graph) {
        model_graph_run(world, graph, vox);
    }
}
