// tst: chunk_io, a chunk's VoxelNode saved to a file and loaded back is the same tree
//  - random trees, compared voxel by voxel with the original (and their node counts)
//  - loading over an existing, different tree replaces it (opens and closes branches)
//  - a truncated file fails without crashing
//  - saving twice gives the same bytes
//  - a file whose has_children bytes are all 1 is refused by the depth cap, not recursed until the stack overflows
//  - run: bash bsh/tst.sh chunk_io
#define zox_tst_io_depth 5
#define zox_tst_io_size (1 << zox_tst_io_depth)
#define zox_tst_io_volume (zox_tst_io_size * zox_tst_io_size * zox_tst_io_size)

uint zox_tst_io_seed = 4321;

static inline uint zox_tst_io_rand() {
    uint x = zox_tst_io_seed;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    zox_tst_io_seed = x;
    return x;
}

static inline byte3 zox_tst_io_position(int i) {
    return (byte3) { i % zox_tst_io_size, (i / zox_tst_io_size) % zox_tst_io_size, i / (zox_tst_io_size * zox_tst_io_size) };
}

static inline void zox_tst_io_random_tree(VoxelNode* node, int count, byte values) {
    create_VoxelNode(node);
    for (int i = 0; i < count; i++) {
        set_VoxelNode(node, zox_tst_io_depth, zox_tst_io_position(zox_tst_io_rand() % zox_tst_io_volume), zox_tst_io_rand() % values);
    }
    reduce_VoxelNode(node);
}

static inline int zox_tst_io_count_nodes(const VoxelNode* node) {
    const VoxelNode* kids = get_children_VoxelNode(node);
    if (!kids) {
        return 1;
    }
    int count = 1;
    for (int i = 0; i < octree_length; i++) {
        count += zox_tst_io_count_nodes(&kids[i]);
    }
    return count;
}

static inline int zox_tst_io_differences(const VoxelNode* a, const VoxelNode* b) {
    int differences = 0;
    for (int i = 0; i < zox_tst_io_volume; i++) {
        const byte3 p = zox_tst_io_position(i);
        differences += getv_VoxelNode(a, zox_tst_io_depth, p) != getv_VoxelNode(b, zox_tst_io_depth, p);
    }
    return differences;
}

// saves to a temp file, returns its bytes (caller frees), size in size_out
static inline byte* zox_tst_io_save(const VoxelNode* node, long* size_out) {
    FILE* file = tmpfile();
    if (!file) {
        return NULL;
    }
    save_voxel_node(file, (chunk_voxels) { (VoxelNode*) node });
    *size_out = ftell(file);
    rewind(file);
    byte* bytes = malloc(*size_out > 0 ? *size_out : 1);
    if (fread(bytes, 1, *size_out, file) != (size_t) *size_out) {
        free(bytes);
        bytes = NULL;
    }
    fclose(file);
    return bytes;
}

static inline byte zox_tst_io_load(ecs* world, const byte* bytes, long size, VoxelNode* node) {
    FILE* file = tmpfile();
    if (!file) {
        return 0;
    }
    fwrite(bytes, 1, size, file);
    rewind(file);
    byte loaded = load_voxel_node(world, file, (chunk_voxels) { node }, zox_tst_io_depth);
    fclose(file);
    return loaded;
}

byte zox_tst_chunk_io_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_chunk_io_check(ecs* world) {
    const int fills[] = { 0, 20, 800, 12000 };
    for (int f = 0; f < 4; f++) {
        VoxelNode original;
        zox_tst_io_random_tree(&original, fills[f], 4);
        long size = 0;
        byte* bytes = zox_tst_io_save(&original, &size);
        zox_tst_check(bytes, "[%i] save failed", fills[f]);
        if (!bytes) {
            collapse_VoxelNode(&original);
            continue;
        }
        // a node saves as 2 bytes (value, has children)
        const int nodes = zox_tst_io_count_nodes(&original);
        zox_tst_check(size == nodes * 2, "[%i] saved [%li] bytes for [%i] nodes", fills[f], size, nodes);
        // load into a fresh node
        VoxelNode loaded;
        create_VoxelNode(&loaded);
        zox_tst_check(zox_tst_io_load(world, bytes, size, &loaded), "[%i] load failed", fills[f]);
        zox_tst_check(!zox_tst_io_differences(&original, &loaded), "[%i] fresh load differs in [%i] voxels", fills[f], zox_tst_io_differences(&original, &loaded));
        zox_tst_check(zox_tst_io_count_nodes(&loaded) == nodes, "[%i] fresh load has [%i] nodes, saved [%i]", fills[f], zox_tst_io_count_nodes(&loaded), nodes);
        // save the loaded tree again, same bytes
        long size2 = 0;
        byte* bytes2 = zox_tst_io_save(&loaded, &size2);
        zox_tst_check(bytes2 && size2 == size && !memcmp(bytes, bytes2, size), "[%i] saving the loaded tree gave different bytes", fills[f]);
        free(bytes2);
        // load over a different existing tree, it must be replaced completely
        VoxelNode existing;
        zox_tst_io_random_tree(&existing, 6000, 7);
        zox_tst_check(zox_tst_io_load(world, bytes, size, &existing), "[%i] load over existing failed", fills[f]);
        zox_tst_check(!zox_tst_io_differences(&original, &existing), "[%i] load over an existing tree differs in [%i] voxels", fills[f], zox_tst_io_differences(&original, &existing));
        zox_tst_check(zox_tst_io_count_nodes(&existing) == nodes, "[%i] load over existing has [%i] nodes, saved [%i] (old branches left open)", fills[f], zox_tst_io_count_nodes(&existing), nodes);
        // truncated files fail cleanly
        if (size > 4) {
            VoxelNode truncated;
            create_VoxelNode(&truncated);
            zox_tst_io_load(world, bytes, size / 2, &truncated);
            collapse_VoxelNode(&truncated);
            VoxelNode empty;
            create_VoxelNode(&empty);
            zox_tst_check(!zox_tst_io_load(world, bytes, 0, &empty), "[%i] loading an empty file reported success", fills[f]);
            collapse_VoxelNode(&empty);
        }
        free(bytes);
        collapse_VoxelNode(&original);
        collapse_VoxelNode(&loaded);
        collapse_VoxelNode(&existing);
    }
}

// an empty BlockDatas (its lock ready)
static inline BlockDatas zox_tst_datas_new() {
    BlockDatas datas = { 0 };
    spinlock_init(&datas.lock);
    return datas;
}

// tst: block_table_remap, a saved chunk rewritten through a block remap (io/sys/block_table.c): each voxel its new
//  index, a removed block air, the rest as they were, its block datas kept
//  - run: bash bsh/tst.sh block_table_remap
void zox_tst_block_table_remap_check(ecs* world) {
    VoxelNode original;
    zox_tst_io_random_tree(&original, 3000, 5);
    const char* path = zox_tst_path("block_table_remap.dat");
    FILE* out = fopen(path, "wb");
    zox_tst_check(out != NULL, "couldn't write [%s]", path);
    if (!out) {
        return;
    }
    save_voxel_node(out, (chunk_voxels) { &original });
    // a block data, kept through the remap
    BlockDatas datas = zox_tst_datas_new();
    set_block_data(&datas, (byte3) { 3, 4, 5 }, 6);
    save_block_datas(out, &datas);
    dispose_BlockDatas(&datas);
    fclose(out);
    byte remap[256];
    for (int i = 0; i < 256; i++) {
        remap[i] = i;
    }
    remap[1] = 3;   // swapped
    remap[3] = 1;
    remap[4] = 0;   // removed, air
    zox_tst_check(block_table_remap_chunk(world, path, remap), "the chunk didn't remap");
    FILE* in = fopen(path, "rb");
    VoxelNode loaded;
    create_VoxelNode(&loaded);
    load_voxel_node(world, in, (chunk_voxels) { &loaded }, zox_tst_io_depth);
    BlockDatas loaded_datas = zox_tst_datas_new();
    load_block_datas(in, &loaded_datas);
    fclose(in);
    zox_tst_check(get_block_data(&loaded_datas, (byte3) { 3, 4, 5 }) == 6, "its block data wasn't kept through the remap");
    dispose_BlockDatas(&loaded_datas);
    int wrong = 0;
    for (int i = 0; i < zox_tst_io_volume; i++) {
        const byte3 p = zox_tst_io_position(i);
        wrong += getv_VoxelNode(&loaded, zox_tst_io_depth, p) != remap[getv_VoxelNode(&original, zox_tst_io_depth, p)];
    }
    zox_tst_check(!wrong, "[%i] voxels didn't remap", wrong);
    collapse_VoxelNode(&original);
    collapse_VoxelNode(&loaded);
    remove(path);
}

// tst: block_datas_io, a chunk's block datas (fun/block_data.c) saved after its octree and loaded back
//  - set, changed and removed by position (set_block_data, 0 removes), a 10 byte entry too
//  - a chunk with two one byte entries saves 3 + 2 * 5 bytes more than its octree, both back after loading
//  - a chunk with none saves its octree's bytes only (as before), loads none; an older file (octree only) loads none
//  - a buffer whose last entry's length byte reaches past its end is refused
//  - run: bash bsh/tst.sh block_datas_io
void zox_tst_block_datas_io_check(ecs* world) {
    BlockDatas datas = zox_tst_datas_new();
    set_block_data(&datas, (byte3) { 1, 2, 3 }, 5);
    set_block_data(&datas, (byte3) { 4, 5, 6 }, 9);
    set_block_data(&datas, (byte3) { 7, 7, 7 }, 2);
    set_block_data(&datas, (byte3) { 4, 5, 6 }, 10);
    set_block_data(&datas, (byte3) { 7, 7, 7 }, 0);
    // a longer one (a sign's text), set and removed between the others
    set_block_data_bytes(&datas, (byte3) { 2, 2, 2 }, (const byte*) "hello sign", 10);
    byte text_length = 0;
    const byte* text = get_block_data_bytes(&datas, (byte3) { 2, 2, 2 }, &text_length);
    zox_tst_check(text && text_length == 10 && !memcmp(text, "hello sign", 10), "a 10 byte entry read back [%i] bytes", text_length);
    set_block_data_bytes(&datas, (byte3) { 2, 2, 2 }, NULL, 0);
    zox_tst_check(count_block_datas(&datas) == 2 && get_block_data(&datas, (byte3) { 1, 2, 3 }) == 5 &&
        get_block_data(&datas, (byte3) { 4, 5, 6 }) == 10 && !get_block_data(&datas, (byte3) { 7, 7, 7 }),
        "set, changed and removed: [%i] entries, values [%i %i %i]", count_block_datas(&datas), get_block_data(&datas, (byte3) { 1, 2, 3 }),
        get_block_data(&datas, (byte3) { 4, 5, 6 }), get_block_data(&datas, (byte3) { 7, 7, 7 }));
    VoxelNode node;
    zox_tst_io_random_tree(&node, 800, 4);
    long octree_size_bytes = 0;
    byte* octree_bytes = zox_tst_io_save(&node, &octree_size_bytes);
    // with block datas
    FILE* file = tmpfile();
    save_voxel_node(file, (chunk_voxels) { &node });
    save_block_datas(file, &datas);
    const long size = ftell(file);
    zox_tst_check(size == octree_size_bytes + 3 + 2 * 5, "with two block datas it's [%li] bytes, its octree [%li]", size, octree_size_bytes);
    rewind(file);
    VoxelNode loaded;
    create_VoxelNode(&loaded);
    BlockDatas loaded_datas = zox_tst_datas_new();
    const byte ok = load_voxel_node(world, file, (chunk_voxels) { &loaded }, zox_tst_io_depth) && load_block_datas(file, &loaded_datas);
    fclose(file);
    zox_tst_check(ok, "loading a chunk with block datas failed");
    zox_tst_check(!zox_tst_io_differences(&node, &loaded), "its octree loaded back different");
    zox_tst_check(count_block_datas(&loaded_datas) == 2 && get_block_data(&loaded_datas, (byte3) { 1, 2, 3 }) == 5 &&
        get_block_data(&loaded_datas, (byte3) { 4, 5, 6 }) == 10, "its block datas loaded back as [%i] entries", count_block_datas(&loaded_datas));
    // with none: its octree only, as before
    BlockDatas none = zox_tst_datas_new();
    file = tmpfile();
    save_voxel_node(file, (chunk_voxels) { &node });
    save_block_datas(file, &none);
    const long none_size = ftell(file);
    zox_tst_check(none_size == octree_size_bytes, "with no block datas it's [%li] bytes, not its octree's [%li]", none_size, octree_size_bytes);
    fclose(file);
    // an older file, octree only, loads none
    file = tmpfile();
    fwrite(octree_bytes, 1, octree_size_bytes, file);
    rewind(file);
    VoxelNode old;
    create_VoxelNode(&old);
    BlockDatas old_datas = zox_tst_datas_new();
    zox_tst_check(load_voxel_node(world, file, (chunk_voxels) { &old }, zox_tst_io_depth) && load_block_datas(file, &old_datas) && !old_datas.length,
        "an older file loaded [%i] block datas", old_datas.length);
    fclose(file);
    // a buffer whose last entry's length byte reaches past its end is refused
    BlockDatas past = zox_tst_datas_new();
    file = tmpfile();
    {
        const byte section = block_datas_section;
        const ushort size = 5;   // position 3, length 1, data 1
        const byte entry[5] = { 1, 2, 3, 255, 7 };   // the length byte says 255, the buffer holds 1
        fwrite(&section, 1, 1, file);
        fwrite(&size, sizeof(ushort), 1, file);
        fwrite(entry, 1, size, file);
    }
    rewind(file);
    zox_tst_check(!load_block_datas(file, &past) && !past.length, "a length byte past the buffer's end loaded [%i]", past.length);
    fclose(file);
    dispose_BlockDatas(&past);
    free(octree_bytes);
    dispose_BlockDatas(&datas);
    dispose_BlockDatas(&loaded_datas);
    dispose_BlockDatas(&old_datas);
    collapse_VoxelNode(&node);
    collapse_VoxelNode(&loaded);
    collapse_VoxelNode(&old);
}

// tst: block_table_trunc, a cut or damaged saved chunk file is refused, never crashes (io/sys/load.c, block_table.c)
//  - the good file loads whole, voxel by voxel as it saved
//  - cut at 0 bytes, 1 byte and half: each refused, its bytes left as they were cut, none crashes; 1 byte short: its
//    octree is whole and loads whole, the sections refused, the file left as it was
//  - its first byte at 255 is a value, the file loads whole
//  - a blocks.txt with more lines than block_table_max reads its first block_table_max
//  - run: bash bsh/tst.sh block_table_trunc
void zox_tst_block_table_trunc_check(ecs* world) {
    VoxelNode original;
    zox_tst_io_random_tree(&original, 3000, 5);
    const char* path = zox_tst_path("block_table_trunc.dat");
    FILE* out = fopen(path, "wb");
    zox_tst_check(out != NULL, "couldn't write [%s]", path);
    if (!out) {
        collapse_VoxelNode(&original);
        return;
    }
    save_voxel_node(out, (chunk_voxels) { &original });
    BlockDatas datas = zox_tst_datas_new();
    set_block_data(&datas, (byte3) { 3, 4, 5 }, 6);
    save_block_datas(out, &datas);
    dispose_BlockDatas(&datas);
    fclose(out);
    // the file's bytes, for the cuts
    FILE* in = fopen(path, "rb");
    fseek(in, 0, SEEK_END);
    const long size = ftell(in);
    rewind(in);
    byte* bytes = malloc(size > 0 ? size : 1);
    zox_tst_check(size > 0 && fread(bytes, 1, size, in) == (size_t) size, "reading [%s] failed", path);
    fclose(in);
    if (!bytes) {
        remove(path);
        collapse_VoxelNode(&original);
        return;
    }
    // the good file loads whole, exactly as it saved
    VoxelNode loaded;
    create_VoxelNode(&loaded);
    in = fopen(path, "rb");
    const byte whole = load_voxel_node(world, in, (chunk_voxels) { &loaded }, zox_tst_io_depth);
    fclose(in);
    zox_tst_check(whole, "the good file was refused");
    zox_tst_check(!zox_tst_io_differences(&original, &loaded), "the good file loaded [%i] voxels different",
        zox_tst_io_differences(&original, &loaded));
    collapse_VoxelNode(&loaded);
    // cut at 0 bytes, 1 byte, half and 1 byte short: none crashes, each refused or loads what is whole
    const long cuts[] = { 0, 1, size / 2, size - 1 };
    byte remap[256];
    for (int i = 0; i < 256; i++) {
        remap[i] = i;
    }
    for (int c = 0; c < 4; c++) {
        const long cut = cuts[c];
        out = fopen(path, "wb");
        fwrite(bytes, 1, cut, out);
        fclose(out);
        // the chunk's load refuses it, its bytes left as they were cut
        zox_tst_check(!block_table_remap_chunk(world, path, remap), "the cut of [%li] bytes remapped", cut);
        in = fopen(path, "rb");
        fseek(in, 0, SEEK_END);
        zox_tst_check(ftell(in) == cut, "the cut of [%li] bytes left [%li]", cut, ftell(in));
        fclose(in);
        // its octree: the 0, 1 byte and half cuts leave it short, refused; 1 byte short leaves it whole, loaded
        create_VoxelNode(&loaded);
        in = fopen(path, "rb");
        const byte loaded_ok = load_voxel_node(world, in, (chunk_voxels) { &loaded }, zox_tst_io_depth);
        fclose(in);
        if (cut == size - 1) {
            zox_tst_check(loaded_ok, "the 1 byte short cut's octree was refused");
            zox_tst_check(!zox_tst_io_differences(&original, &loaded), "the 1 byte short cut loaded [%i] voxels different",
                zox_tst_io_differences(&original, &loaded));
        } else {
            zox_tst_check(!loaded_ok, "the cut of [%li] bytes loaded", cut);
        }
        collapse_VoxelNode(&loaded);
    }
    // its first byte at the biggest is a value, the file loads whole
    bytes[0] = 255;
    out = fopen(path, "wb");
    fwrite(bytes, 1, size, out);
    fclose(out);
    in = fopen(path, "rb");
    create_VoxelNode(&loaded);
    zox_tst_check(load_voxel_node(world, in, (chunk_voxels) { &loaded }, zox_tst_io_depth), "a file with its first byte at 255 was refused");
    fclose(in);
    collapse_VoxelNode(&loaded);
    // a blocks.txt with more lines than block_table_max reads its first block_table_max, bounded
    const char* table = zox_tst_path("block_table_trunc.txt");
    out = fopen(table, "w");
    zox_tst_check(out != NULL, "couldn't write [%s]", table);
    if (out) {
        for (int i = 0; i < block_table_max + 5; i++) {
            fprintf(out, "block_%i\n", i);
        }
        fclose(out);
        char ids[block_table_max][block_id_max];
        zox_tst_check(block_table_read(table, ids) == block_table_max, "a table of [%i] lines didn't read [%i]",
            block_table_max + 5, block_table_max);
        remove(table);
    }
    free(bytes);
    remove(path);
    collapse_VoxelNode(&original);
}

// tst: load_voxel_depth, the load takes a depth budget: a damaged file whose has_children bytes are all 1 would
//  recurse until the stack overflows, at depth 0 it is refused, a node that fits its budget still loads
//  - run: bash bsh/tst.sh load_voxel_depth
void zox_tst_load_voxel_depth_check(ecs* world) {
    // 4 MB all 1: every node says it has children, without the cap this recurses until the stack overflows
    FILE* file = tmpfile();
    zox_tst_check(file != NULL, "tmpfile failed");
    if (!file) {
        return;
    }
    byte ones[4096];
    memset(ones, 1, sizeof(ones));
    for (int i = 0; i < 1024; i++) fwrite(ones, 1, sizeof(ones), file);
    rewind(file);
    VoxelNode node;
    create_VoxelNode(&node);
    zox_tst_check(!load_voxel_node(world, file, (chunk_voxels) { &node }, zox_tst_io_depth), "the all-1 file was loaded");
    collapse_VoxelNode(&node);
    fclose(file);
    // a good node of depth 2 still loads, its voxels as they saved
    VoxelNode tree;
    create_VoxelNode(&tree);
    for (byte x = 0; x < 4; x++) {
        set_VoxelNode(&tree, 2, (byte3) { x, 0, 0 }, x + 1);
    }
    file = tmpfile();
    zox_tst_check(file != NULL, "tmpfile failed");
    if (!file) {
        collapse_VoxelNode(&tree);
        return;
    }
    save_voxel_node(file, (chunk_voxels) { &tree });
    rewind(file);
    VoxelNode loaded;
    create_VoxelNode(&loaded);
    zox_tst_check(load_voxel_node(world, file, (chunk_voxels) { &loaded }, 2), "the good node was refused");
    for (byte x = 0; x < 4; x++) {
        zox_tst_check(getv_VoxelNode(&loaded, 2, (byte3) { x, 0, 0 }) == x + 1,
            "the voxel at [%i 0 0] is [%i], not [%i]", x, getv_VoxelNode(&loaded, 2, (byte3) { x, 0, 0 }), x + 1);
    }
    zox_tst_check(!getv_VoxelNode(&loaded, 2, (byte3) { 3, 3, 3 }), "an empty voxel loaded as set");
    fclose(file);
    collapse_VoxelNode(&tree);
    collapse_VoxelNode(&loaded);
}

void zox_tsts_chunks3_io() {
    zox_tst_add("block_datas_io", zox_tst_chunk_io_ready, zox_tst_block_datas_io_check, 30);
    zox_tst_add("chunk_io", zox_tst_chunk_io_ready, zox_tst_chunk_io_check, 30);
    zox_tst_add("block_table_remap", zox_tst_chunk_io_ready, zox_tst_block_table_remap_check, 30);
    zox_tst_add("block_table_trunc", zox_tst_chunk_io_ready, zox_tst_block_table_trunc_check, 30);
    zox_tst_add("load_voxel_depth", zox_tst_chunk_io_ready, zox_tst_load_voxel_depth_check, 30);
}
