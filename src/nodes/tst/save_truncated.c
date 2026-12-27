// A cut or damaged saved graph file never crashes the loader: it refuses it, or loads a whole graph
//  - cuts of a good file: 0 bytes, 1 byte, half, one byte short (its last newline), and the first count
//    forged to the largest uint; the loader checks every index against the list it has built, so each cut
//    is refused whole, or loads as a smaller whole graph, never half loaded
//  - one byte short loads whole: the file's last byte is its last newline, and a last line needs none
//  - run: bash bsh/tst.sh node_save_truncated
static void node_save_truncated_write(const char* path, const char* bytes, size_t count) {
    FILE* file = fopen(path, "wb");
    if (file) {
        fwrite(bytes, 1, count, file);
        fclose(file);
    }
}

// a whole file's bytes, NULL if it couldn't read it
static char* node_save_truncated_whole(const char* path, size_t* length) {
    *length = 0;
    FILE* file = fopen(path, "rb");
    if (!file) {
        return NULL;
    }
    fseek(file, 0, SEEK_END);
    const long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    char* bytes = size > 0 ? malloc((size_t) size) : NULL;
    if (bytes && fread(bytes, 1, (size_t) size, file) != (size_t) size) {
        free(bytes);
        bytes = NULL;
    } else {
        *length = (size_t) size;
    }
    fclose(file);
    return bytes;
}

static void node_save_truncated_check(ecs* world) {
    const entity graph = spawn_nodegraph(world, 0, "truncated graph");
    for (int i = 0; i < 3; i++) {
        char label[32];
        snprintf(label, sizeof(label), "value %d", i);
        const entity variable = spawn_node_variable(world, graph, label);
        zox_setv(variable, IntValue, i * 1000 - 1);
    }
    const char* good_path = zox_tst_path("good.graph");
    const byte saved = save_nodegraph(world, graph, good_path);
    zox_tst_check(saved, "saving the graph failed");
    if (!saved) {
        return;
    }
    // the good file round trips: its values and its children
    const entity loaded = load_nodegraph(world, 0, good_path);
    const entity last = loaded ? find_node_variable(world, loaded, "value 2") : 0;
    zox_tst_check(loaded && zox_get_children_count(world, loaded) == 3 &&
        last && zox_getv(last, IntValue) == 1999,
        "the good file did not round trip");
    if (loaded) {
        zox_delete(loaded);
    }
    size_t length = 0;
    char* bytes = node_save_truncated_whole(good_path, &length);
    zox_tst_check(bytes && length > 1, "reading the good file failed");
    if (!bytes) {
        return;
    }
    // 0 bytes: nothing to read, refused
    const char* empty_path = zox_tst_path("empty.graph");
    node_save_truncated_write(empty_path, bytes, 0);
    zox_tst_check(!load_nodegraph(world, 0, empty_path), "the empty file was not refused");
    // 1 byte: the file's first byte only, refused
    const char* one_path = zox_tst_path("one.graph");
    node_save_truncated_write(one_path, bytes, 1);
    zox_tst_check(!load_nodegraph(world, 0, one_path), "the 1 byte file was not refused");
    // half: refused, or a smaller whole graph (any variable it kept has its value)
    const char* half_path = zox_tst_path("half.graph");
    node_save_truncated_write(half_path, bytes, length / 2);
    const entity half = load_nodegraph(world, 0, half_path);
    if (half) {
        const entity kept = find_node_variable(world, half, "value 0");
        zox_tst_check(!kept || !zox_has(kept, IntValue) || zox_getv(kept, IntValue) == -1,
            "the half file loaded a broken value");
        zox_delete(half);
    }
    // one byte short: the file's last byte is its last newline, dropping it loses nothing: loads whole
    const char* short_path = zox_tst_path("short.graph");
    node_save_truncated_write(short_path, bytes, length - 1);
    const entity short_loaded = load_nodegraph(world, 0, short_path);
    const entity short_last = short_loaded ? find_node_variable(world, short_loaded, "value 2") : 0;
    zox_tst_check(short_loaded && zox_get_children_count(world, short_loaded) == 3 &&
        short_last && zox_getv(short_last, IntValue) == 1999,
        "the 1 byte short file did not load whole");
    if (short_loaded) {
        zox_delete(short_loaded);
    }
    // the first count forged to the largest uint: refused, it can't be an entity place
    const char* forged_path = zox_tst_path("forged.graph");
    const char* first_end = memchr(bytes, '\n', length);
    FILE* forged = fopen(forged_path, "wb");
    zox_tst_check(forged, "can't write the forged file");
    if (forged) {
        fwrite("entity 4294967295\n", 1, 18, forged);
        const char* after_first = first_end ? first_end + 1 : bytes + length;
        fwrite(after_first, 1, (size_t) (bytes + length - after_first), forged);
        fclose(forged);
    }
    zox_tst_check(!load_nodegraph(world, 0, forged_path), "the forged first count was not refused");
    free(bytes);
    zox_delete(graph);
}
