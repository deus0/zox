// Writes one complete initial tree transaction to an exclusively owned stream.
static byte save_tree_write_detail(ecs* world, entity root, FILE* file, byte all_detail) {
    if (!file || !root || save_tree_owner(world, root) != root) return 0;
    trees_buffer buffer = { .form = save_file_form() };
    const byte written = trees_encode(world, &buffer, root, root, 0, 0, all_detail) &&
        save_frame_write(file, buffer.data, buffer.length);
    free(buffer.data);
    return written;
}

byte save_tree_write(ecs* world, entity root, FILE* file) {
    return save_tree_write_detail(world, root, file, 0);
}

static entity save_tree_read_prefix(
    ecs* world, FILE* file, long* committed, long* snapshot, trees_replay_links* links)
{
    if (!file || !zox_world_writable(world)) return 0;
    byte* data;
    size_t length;
    if (save_frame_read(file, &data, &length) != save_frame_ready) return 0;
    if (snapshot) *snapshot = ftell(file);
    entity root = 0;
    const trees_form form = save_file_form();
    const trees_cursor cursor = { data, length, form };
    if (!trees_replay(world, cursor, &root, links)) {
        if (root) zox_delete(root);
        root = 0;
    }
    free(data);
    while (root) {
        const long position = ftell(file);
        const enum save_frame_result result = save_frame_read(file, &data, &length);
        if (position >= 0 && (result == save_frame_end || result == save_frame_incomplete)) {
            *committed = position;
            break;
        }
        const trees_cursor patch = { data, length, form };
        const byte applied = result == save_frame_ready && trees_apply_patch(world, patch, &root, links);
        free(data);
        if (!applied) {
            zox_delete(root);
            root = 0;
        }
    }
    return root;
}

static void save_tree_publish_loaded(ecs* world, entity root) {
    zox_remove(root, Loading);
    zox_add(root, Loaded);
}

// Recreates a fresh tree from the journal and ignores an interrupted final frame.
entity save_tree_read(ecs* world, FILE* file) {
    long committed;
    trees_replay_links links = { 0 };
    entity root = save_tree_read_prefix(world, file, &committed, NULL, &links);
    const trees_form form = save_file_form();
    if (root && !trees_replay_links_resolve(world, &links, &form)) {
        zox_delete(root);
        root = 0;
    }
    free(links.records);
    if (root) save_tree_publish_loaded(world, root);
    return root;
}
