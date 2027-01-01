// a level's built once its graph's file is read and every graph in it has its steps
static entity level_graph_find(ecs* world, const char* name) {
    entity found = 0;
    zox_each_begin(LevelGraph);
        // not one that's in another
        const entity parent = zox_get_parent(world, e);
        if (!found && zox_has(e, NodeGraph) && !(zox_valid(parent) && zox_has(parent, LevelGraph)) && !strcmp(zox_get(e, ZoxName)->value, name)) {
            found = e;
        }
    zox_each_end();
    return found;
}

// a level's name with values after it: another of the first word's graph, read once that is there
static void level_graph_vary(ecs* world, entity level, const char* name) {
    char called[64];
    const char* words = strchr(name, ' ');
    snprintf(called, sizeof(called), "%.*s", words ? (int) (words - name) : 0, name);
    const entity graph = words && !zox_has(level, LevelWrong) ? level_graph_find(world, called) : 0;
    if (graph && !load_nodegraph_given(world, graph, words + 1, name)) {
        zox_add(level, LevelWrong);     // said once, and not tried again
    }
}

void level_build_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZoxName);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZoxName, name);
        const entity graph = level_graph_find(world, name->value);
        if (!graph) {
            level_graph_vary(world, e, name->value);
            continue;
        }
        if (!level_graph_ready(world, e, graph)) {
            continue;
        }
        level_build b = { .world = world, .level = e, .theme = find_color_theme_over(world, e), .alone = zox_has(e, LevelAlone) };
        level_graph_run(&b, graph, float3_zero);
        level_build_spawn(&b);
        zox_logv("[level] [%s] built, [%i] boxes", name->value, b.boxes_count);
        zox_free(b.boxes);
        zox_free(b.wires);
        zox_free(b.lights);
        zox_remove(e, BuilderWaits);
        zox_add(e, LevelBuilt);     // its portals open (eve/_.c)
    }
    zox_sys_on_end();
} zoxd_system(level_build_system);
