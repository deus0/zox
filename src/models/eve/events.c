// the models' events, after the systems and the tools they call (tool, dbg). Their graph's steps are before the systems (_.c)
static void process_launch_models(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "models"), argv)) {
            if (!strcmp(argv[1], "--nodegraph-tool") || !strcmp(argv[1], "--models-nodegraph-tool")) {
                nodegraph_tool_launch(world, &nodegraph_tool, zox_id(NodegraphTool), argv[2]);
                zox_enable(zox_id(nodegraph_tool_system));
            } else if (!strcmp(argv[1], "--model-slices")) {
                model_slices_launch(world, argv[2]);
            } else if (!strcmp(argv[1], "--model-picture")) {
                model_picture_launch(world, argv[2]);
            } else if (!strcmp(argv[1], "--model-variety")) {
                model_variety_launch(world, argv[2]);
            } else if (!strcmp(argv[1], "--block-res")) {
                const int depth = argv[2] ? atoi(argv[2]) : 0;
                if (depth >= block_depth_limits.x && depth <= block_depth_limits.y) {
                    block_depth_set(world, depth);
                } else {
                    zox_logw("--block-res expects %i to %i", block_depth_limits.x, block_depth_limits.y);
                }
            } else {
                process_arguments_voxes(world, argv, 3);
            }
        }
    }
}

static void models_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        models_settings(world, it->entities[i]);
    }
}

void zox_events_models(ecs* world) {
    zox_on_add(graph_file_initialize_event, [in] saves.FolderPath, [none] models.GraphFile, [none] core.Initialize);
    zox_on_add(vox_file_initialize_event, [none] models.VoxFile, [none] core.Initialize);
    zox_on_add(vox_file_register_event, [none] models.VoxFile, [none] saves.Loaded);
    zox_on_add(process_launch_models, [none] args.ArgInvoke);
    // its settings: spawned under the settings entity, applied when one changes
    zox_on_add(models_settings_event, [none] settings.Settings, [none] core.Initialize);
    zox_on_add(
        models_settings_on_dirty,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
}
