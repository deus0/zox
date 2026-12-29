// a graph's file read under parent, either form: save_nodegraph's records or lines written by hand; 0 if it couldn't
entity load_nodegraph(ecs* world, entity parent, const char* path) {
    FILE* file = fopen(path, "r");
    if (!file) {
        zox_loge("[load_nodegraph] can't read [%s]", path);
        return 0;
    }
    if (!nodegraph_is_lines(file)) {
        return load_nodegraph_records(world, parent, file, path);
    }
    int wrong;
    const entity graph = load_nodegraph_lines(world, file, path, &wrong);
    fclose(file);
    if (graph && parent) {
        zox_set_parent_non_fragment(world, graph, parent);
    }
    return graph;
}
