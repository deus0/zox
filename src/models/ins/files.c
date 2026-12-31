void spawn_file_type_voxes(ecs* world) {
    const entity type = spawn_file_type(world, "voxes", ".vox", 0);
    zox_add(type, VoxFile);
    files_hashmap_voxes = create_string_hashmap(1);
}

static void vox_file_initialize_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity file = it->entities[i];
        const char* path = zox_getv(file, FolderPath);
        vox_file data = { 0 };
        if (read_vox(path, &data) == EXIT_FAILURE || !data.chunks) {
            dispose_vox_file(&data);
            continue;
        }
        byte depth = pick_node_depth(data.chunks[0].size.xyz);
        const byte made_depth = read_vox_import_depth(path);
        if (made_depth && made_depth < vox_import_depth) {
            depth = vox_import_depth;
        }
        char name[128];
        snprintf(name, sizeof(name), "vox_file_%s", path);
        const entity model = spawn_vox_lods(world, file, name, depth, NULL);
        zox_link(world, file, AssetLink, model);
        dispose_vox_file(&data);
    }
}

static void vox_file_register_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity model = zox_get_link(world, it->entities[i], AssetLink);
        if (!zox_valid(model)) {
            continue;
        }
        const char* path = zox_getv(it->entities[i], FolderPath);
        const char* slash = strrchr(path, '/');
        const char* backslash = strrchr(path, '\\');
        const char* basename = slash ? slash + 1 : path;
        if (backslash && backslash + 1 > basename) {
            basename = backslash + 1;
        }
        char filename[128];
        snprintf(filename, sizeof(filename), "%s", basename);
        char* extension = strrchr(filename, '.');
        if (extension) {
            *extension = 0;
        }
        string_hashmap_add(files_hashmap_voxes, new_string_data(filename), model);
    }
}

typedef struct {
    entity graph;
    const char* name;
} NamedGraph;

static int graph_file_order(const void* a, const void* b) {
    return strcmp(((const NamedGraph*) a)->name, ((const NamedGraph*) b)->name);
}

// the graphs of res/graphs of a kind (BlockGraph, ItemGraph), by name: the same order whatever a folder is read in. The caller frees them
NamedGraph* collect_graph_files(ecs* world, entity kind, int* count) {
    entity_array_d* files = zox_each_collect(world, zox_id(GraphFile));
    NamedGraph* graphs = malloc(int_max(1, files->size) * sizeof(NamedGraph));
    *count = 0;
    for (size_t i = 0; i < files->size; i++) {
        const entity graph = zox_get_link(world, files->data[i], AssetLink);
        if (zox_valid(graph) && zox_has_id(graph, kind)) {
            graphs[(*count)++] = (NamedGraph) { graph, zox_get(graph, ZoxName)->value };
        }
    }
    dispose_entity_array_d(files);
    qsort(graphs, *count, sizeof(NamedGraph), graph_file_order);
    return graphs;
}

void spawn_file_type_graphs(ecs* world) {
    zox_add(spawn_file_type(world, "graphs", ".graph", 0), GraphFile);
}

// the graph of a loaded file by the end of its path ("people/eve.graph"), 0 if there's none
entity find_graph_file(ecs* world, const char* path) {
    entity_array_d* files = zox_each_collect(world, zox_id(GraphFile));
    const size_t length = strlen(path);
    entity graph = 0;
    for (size_t i = 0; i < files->size && !graph; i++) {
        const char* own = zox_has(files->data[i], FolderPath) ? zox_get(files->data[i], FolderPath)->value : NULL;
        const size_t whole = own ? strlen(own) : 0;
        graph = whole >= length && !strcmp(own + whole - length, path) ? zox_get_link(world, files->data[i], AssetLink) : 0;
    }
    dispose_entity_array_d(files);
    return zox_valid(graph) ? graph : 0;
}
