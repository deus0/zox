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
    if (graph) {
        nodegraph_file_set(world, graph, path);     // for another of it, its values others (load_nodegraph_given)
    }
    if (graph && parent) {
        zox_set_parent_non_fragment(world, graph, parent);
    }
    return graph;
}

// another of a graph read from lines, its file read again with words ("width=2 legs=3") for the values and inputs in it, called name.
//  0 if it has no such file, or a word fits nothing in it
entity load_nodegraph_given(ecs* world, entity graph, const char* words, const char* name) {
    const FolderPath* path = zox_has(graph, FolderPath) ? zox_get(graph, FolderPath) : NULL;
    FILE* file = path ? fopen(path->value, "r") : NULL;
    if (!file) {
        zox_loge("[load_nodegraph] [%s] has no file to read again", name);
        return 0;
    }
    int wrong;
    const entity e = nodegraph_is_lines(file) ? load_nodegraph_lines_given(world, file, path->value, words, &wrong) : 0;
    fclose(file);
    if (e) {
        set_ZoxName(world, e, name);
        nodegraph_file_set(world, e, path->value);
    }
    return e;
}

// has its file been written since it was read, or one of a graph in it
byte nodegraph_changed(ecs* world, entity graph) {
    struct stat file;
    if (zox_has(graph, GraphFileTime) && !stat(zox_get(graph, FolderPath)->value, &file) && zox_getv(graph, GraphFileTime) != (double) file.st_mtime) {
        return 1;
    }
    for (entity node = zox_get_link(world, graph, NodeLink); zox_valid(node); node = zox_get_link(world, node, NodeLink)) {
        const entity inner = zox_get_link(world, node, NodeGraphLink);
        if (zox_valid(inner) && nodegraph_changed(world, inner)) {
            return 1;
        }
    }
    return 0;
}

// it and those in it are as their files are now: a wrong file is said once
static void nodegraph_seen(ecs* world, entity graph) {
    struct stat file;
    if (zox_has(graph, GraphFileTime) && !stat(zox_get(graph, FolderPath)->value, &file)) {
        zox_setv(graph, GraphFileTime, (double) file.st_mtime);
    }
    for (entity node = zox_get_link(world, graph, NodeLink); zox_valid(node); node = zox_get_link(world, node, NodeLink)) {
        const entity inner = zox_get_link(world, node, NodeGraphLink);
        if (zox_valid(inner)) {
            nodegraph_seen(world, inner);
        }
    }
}

// its file read again and the graph of it in its place: 0 if that's wrong, and this one stays
entity nodegraph_reread(ecs* world, entity graph) {
    const char* name = zox_get(graph, ZoxName)->value, *words = strchr(name, ' ');
    const entity parent = zox_get_parent(world, graph);
    const entity read = words ? load_nodegraph_given(world, graph, words + 1, name) : load_nodegraph(world, parent, zox_get(graph, FolderPath)->value);
    if (!read) {
        nodegraph_seen(world, graph);
        return 0;
    }
    if (parent && zox_get_link(world, parent, AssetLink)) {
        zox_link(world, parent, AssetLink, read);
    }
    zox_delete(graph);
    return read;
}
