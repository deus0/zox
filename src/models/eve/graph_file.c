// The graphs of res/graphs, the engine's and its game's, loaded as the files are found, before any realm (saves' files, as voxes)
static void graph_file_initialize_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(FolderPath);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(FolderPath, path);
        const entity file = it->entities[i];
        const entity graph = load_nodegraph(world, file, path->value);
        if (graph) {
            zox_link(world, file, AssetLink, graph);
        }
        file_loaded(world, file);   // a wrong one is said and left out, nothing waits for it
    }
}
