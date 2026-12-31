// a graph is of a file: which, and as it was written when
static void nodegraph_file_set(ecs* world, entity graph, const char* path) {
    struct stat file;
    set_FolderPath(world, graph, path);
    zox_setv(graph, GraphFileTime, stat(path, &file) ? 0 : (double) file.st_mtime);
}

