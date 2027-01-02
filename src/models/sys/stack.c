// model graphs run by their stacks (nodes/fun/stack.c): a model's run (ModelRun, ins/process.c) its graph's nodes in
//  order, each a step on its voxels and colours with its run's state (its seed, size, palette, shapes), no process
//  - a wfc step waits for its wfc (GenerateWfc, wfc/sys/worker.c: worker threads), the run going on from the next after
//    (a wear step too: GenerateWear, wear/sys/worker.c)
//  - a preview's (StackSnapshots: eve/snapshot.c) each step snapshotted as it finishes, none otherwise
// seconds a frame running them, the rest go on next frame; debug builds (-O0) run many times slower
//  - a realm's load (tst menu_flow, 2026-12-14): 232 runs, about 1 ms each in release (5 at -O0), done in 50 frames
#ifdef zox_debug
#define model_stack_budget 0.03
#else
#define model_stack_budget 0.004
#endif

static byte model_stack_over() {
    static double frame = -1, began = 0;
    return stack_budget_over(model_stack_budget, &frame, &began);
}

static inline byte model_fill_node(ecs* world, entity node) {
    return zox_has(node, ModelFillNode) || zox_has(node, ModelBoxNode) || zox_has(node, ModelHollowNode) ||
        zox_has(node, ModelFillShapeNode);
}

static byte model_step(ecs* world, ModelRun* run, const StackRun* s, entity vox);

// a repeat: its target's step its count times (nodes' node_repeat_target); a target that waits (a wfc) isn't repeated
static byte model_repeat_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    StackStep target;
    const byte count = node_repeat_target(s, &target);
    StackRun round = *s;
    round.step = &target;
    for (byte i = 0; i < count; i++) {
        do {
            if (model_step(world, run, &round, vox)) {
                zox_loge("[repeat] [%s]'s target waits: it isn't repeated", zox_getn(s->step->node));
                return 1;
            }
        } while (run->part);
    }
    return 0;
}

// node's kind's step on its run's vox, 1 if it's one that has it on its tag (0: its module's own steps, sys/stack.c)
static byte model_kind_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    const entity kind = node_kind(world, s->step->node);
    if (!kind || !zox_has(kind, ModelNodeStep)) {
        return 0;
    }
    if (zox_has(vox, VoxelNode) && zox_has(vox, ColorRGBs)) {
        zox_get(kind, ModelNodeStep)->value(world, run, s, vox);
    } else {
        zox_loge("[model_kind_step] model [%s] has no vox", zox_getn(vox));
    }
    return 1;
}

// one step on run's model; 1 if it waits (a wfc, a wear)
static byte model_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    const entity node = s->step->node;
    if (zox_has(node, ModelGraphNode)) {
        zox_loge("[model_step] [%s] is a whole graph: it isn't repeated", zox_getn(node));
        return 0;
    }
    if (zox_has(node, NodeRepeat)) {
        return model_repeat_step(world, run, s, vox);
    }
    if (model_kind_step(world, run, s, vox)) {
        return 0;
    }
    if (model_fill_node(world, node)) {
        model_fill_step(world, run, s, vox);
    } else if (zox_has(node, ModelPaintNode) || zox_has(node, ModelSprinkleNode) || zox_has(node, ModelSpeckleNode) ||
        zox_has(node, ModelStripesNode))
    {
        model_paint_step(world, run, s, vox);
    } else if (zox_has(node, ModelScatterNode)) {
        model_scatter_step(world, run, s, vox);
    } else if (zox_has(node, ModelColorsNode)) {
        model_colors_step(world, run, s, vox);
    } else if (zox_has(node, ModelSizeNode)) {
        model_size_step(world, run, s, vox);
    } else if (zox_has(node, ModelShapeNode)) {
        model_shape_step(world, s);
    } else if (zox_has(node, ModelMutateNode)) {
        model_mutate_step(world, s, vox);
    } else if (zox_has(node, ModelTracesNode)) {
        model_traces_step(world, s, vox);
    } else if (zox_has(node, ModelLedsNode)) {
        model_leds_step(world, s, vox);
    } else if (zox_has(node, ModelRuneNode)) {
        model_rune_step(world, s, vox);
    } else if (zox_has(node, ModelSurfaceNode)) {
        model_surface_step(world, run, s, vox);
    } else if (limb_node(world, node)) {
        model_limbs_step(world, run, s, vox);
    } else if (wear_node(world, node)) {
        // (in the shape of another it has its cloth already, only its colours are its own)
        return zox_get_link(world, vox, ShapeModelLink) ? 0 : model_wear_start(world, vox);
    } else if (flesh_node(world, node)) {
        model_flesh_node_step(world, run, s, vox);
    } else if (zox_has(node, ModelEndNode)) {
        model_end_step(world, s, vox);
    } else {
        return model_wfc_start(world, node, vox);
    }
    return 0;
}

// into a graph node's graph: its nodes next, on the same model; 0 if its stack's only added now
static byte model_run_into(ecs* world, entity model, ModelRun* run, entity node) {
    const entity graph = zox_get_link(world, node, NodeGraphLink);
    if (!zox_valid(graph)) {
        zox_loge("[model_run_into] [%s] has no graph", zox_getn(node));
        return 1;
    }
    if (!zox_has(graph, GraphStack)) {
        zox_add(graph, GraphStack);
        return 0;
    }
    add_to_ModelRunLevels(zox_getm(model, ModelRunLevels), ((ModelRunLevel) { run->graph, run->step }));
    run->graph = graph;
    run->step = 0;
    return 1;
}

// model's run's steps from its next till it ends (1), waits for a wfc, or the frame's budget is spent
static byte model_stack_run(ecs* world, entity model, ModelRun* run) {
    ModelRunLevels* levels = zox_getm(model, ModelRunLevels);
    // a snapshot a node of its own graph
    const byte snapshots = zox_has(model, StackSnapshots);
    if (!run->begun) {
        run->begun = 1;
        model_run_begin(world, model, run);
    }
    if (run->waiting) {
        run->waiting = 0;   // its wfc done
        if (snapshots && !levels->length) {
            spawn_model_snapshot(world, model, graph_stack(world, run->graph)->steps[run->step - 1].node);
        }
    }
    while (1) {
        const GraphStack* stack = graph_stack(world, run->graph);
        if (run->step == stack->count) {
            if (!levels->length) {
                return 1;
            }
            // back out, after the node it was in
            const ModelRunLevel level = levels->value[levels->length - 1];
            resize_ModelRunLevels(levels, levels->length - 1);
            run->graph = level.graph;
            run->step = level.step;
            if (snapshots && !levels->length) {
                spawn_model_snapshot(world, model, graph_stack(world, run->graph)->steps[run->step - 1].node);
            }
            continue;
        }
        if (model_stack_over()) {
            return 0;
        }
        const StackRun s = { world, &stack->steps[run->step++], NULL, 0, model, stack };
        if (zox_has(s.step->node, ModelGraphNode)) {
            if (!model_run_into(world, model, run, s.step->node)) {
                run->step--;
                return 0;
            }
            continue;
        }
        run->ran++;
        if (model_step(world, run, &s, model)) {
            run->waiting = 1;
            return 0;
        }
        if (run->part) {
            run->step--;        // more of it, this frame or the next
            run->ran--;
            continue;
        }
        if (snapshots && !levels->length) {
            spawn_model_snapshot(world, model, s.step->node);
        }
    }
}

// the voxels of the model its run takes its shape from (their colours its own graph's), once that's made; 0 till then
static byte model_shape_copy(ecs* world, entity model, ModelRun* run) {
    const entity shape = run->shape;
    if (zox_valid(shape) && zox_has(shape, Generating)) {
        return 0;
    }
    run->shape = 0;
    if (!zox_valid(shape) || !zox_has(shape, VoxelNode)) {
        zox_loge("[model_shape_copy] [%s]'s shape is gone", zox_getn(model));
        return 1;
    }
    zox_set_ptr(model, VoxelNode, *zox_get(shape, VoxelNode));      // copied (its copy hook)
    if (zox_has(shape, MaskOctree)) {
        zox_set_ptr(model, MaskOctree, *zox_get(shape, MaskOctree));
    }
    wear_shape_copy(world, model, shape);
    return 0;       // set this frame
}

// models' runs, till the frame's budget: done, their run and Generating gone
//  - two systems of it, the models blocks' faces are baked from (BlockFacesModel) first: the tilemap needs them all, and
//    every chunk's mesh waits on the tilemap (behind a realm's items and bodies, a continued character waited 40 seconds)
static void model_stack_runs(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ModelRun);
    for (int i = 0; i < it->count && !model_stack_over(); i++) {
        zox_sys_e();
        zox_sys_o(ModelRun, run);
        const byte valid = zox_valid(run->graph);
        if (valid && !zox_has(run->graph, GraphStack)) {
            continue;   // its stack added this frame
        }
        if (valid && run->shape && !model_shape_copy(world, e, run)) {
            continue;
        }
        if (valid && !run->begun && model_run_link(world, e, run->graph)) {
            continue;   // its own values linked this frame
        }
        if (valid && !run->begun && model_limbs_begin(world, e, run->graph)) {
            continue;   // what its limbs write added this frame
        }
        if (valid && !run->begun && model_flesh_begin(world, e, run->graph)) {
            continue;   // what its flesh is kept in too
        }
        if (!valid || model_stack_run(world, e, run)) {
            zox_remove(e, ModelRun);
            zox_remove(e, ModelRunShapes);
            zox_remove(e, ModelRunLevels);
            model_flesh_end(world, e);
            zox_remove(e, Generating);
        }
    }
}

void model_stack_blocks_system(iter* it) {
    zox_sys_on_begin();
    model_stack_runs(it);
    zox_sys_on_end();
} zoxd_system(model_stack_blocks_system);

void model_stack_system(iter* it) {
    zox_sys_on_begin();
    model_stack_runs(it);
    zox_sys_on_end();
} zoxd_system(model_stack_system);
