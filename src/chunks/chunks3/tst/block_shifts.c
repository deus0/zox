// tst: block_shifts, a chunk saved and loaded again as its realm's blocks shift: every voxel is still its own block
//  - a realm a session, each with its blocks in another order: some added before the rest, some gone, one come back. The first
//    saves a chunk of all its blocks, each next one loads what the last saved and saves it again
//  - a voxel's block is found by its persistent ID (block_id_of); one whose block has gone is air, and stays air when its block
//    comes back
//  - run: bash bsh/tst.sh block_shifts
#define block_shift_blocks 12
#define zox_tst_list_begins 5       // bytes before its first ID: the mark and how many

// a realm of these blocks, numbered
static entity zox_tst_block_shift_realm(ecs* world, const char* const names[block_shift_blocks]) {
    const entity realm = zox_new();
    zox_add(realm, Realm);
    zox_set(realm, BlockLinks, { 0 });
    for (int i = 0; i < block_shift_blocks && names[i]; i++) {
        const entity e = zox_new();
        set_ZoxName(world, e, names[i]);
        zox_add(e, Block);
        zox_setv(e, BlockIndex, 0);
        zox_set_parent(world, e, realm);
    }
    zox_add(realm, BlocksDirty);
    zox_run(world, zox_id(realm_blocks_dirty_system));
    return realm;
}

static const char* zox_tst_block_shift_id(ecs* world, const BlockLinks* blocks, chunk_voxels voxels, int i) {
    return block_id_at(world, blocks, chunk_voxel(voxels, zox_tst_io_depth, zox_tst_io_position(i)));
}

void zox_tst_block_shifts_check(ecs* world) {
    const char* const sessions[][block_shift_blocks] = {
        { "dirt", "grass", "dirt", "stone", "sand", "dirt", "wood", "leaves" },
        { "dirt", "grass", "dirt", "stone", "sand", "dirt", "wood", "leaves" },                           // nothing shifts
        { "water", "snow", "dirt", "grass", "dirt", "stone", "sand", "dirt", "wood", "leaves", "dirt" },  // some added
        { "leaves", "water", "stone", "dirt", "wood", "dirt", "grass", "dirt", "snow", "dirt" },          // sand gone
        { "sand", "wood", "leaves", "grass", "dirt", "stone", "dirt" },                                   // back, a dirt gone
    };
    typedef struct { char id[block_id_max]; } block_name;
    block_name* was = calloc(zox_tst_io_volume, sizeof(block_name));     // each voxel's ID, "" air or gone
    FILE* file = tmpfile();
    int last_air = 0;
    for (int s = 0; s < (int) (sizeof(sessions) / sizeof(sessions[0])); s++) {
        const entity realm = zox_tst_block_shift_realm(world, sessions[s]);
        const BlockLinks* blocks = zox_get(realm, BlockLinks);
        VoxelNode tree;
        ChunkBlocks list = { 0 };
        create_VoxelNode(&tree);
        const chunk_voxels voxels = { &tree, &list };
        if (!s) {
            zox_tst_check(!strcmp(block_id_at(world, blocks, 1), "block_dirt") && !strcmp(block_id_at(world, blocks, 3), "block_dirt_2"),
                "the dirts aren't numbered");
            for (int i = 0; i < 60000; i++) {
                set_chunk_voxel(voxels, zox_tst_io_depth, zox_tst_io_position(zox_tst_io_rand() % zox_tst_io_volume),
                    zox_tst_io_rand() % (blocks->length + 1), 0);
            }
            for (int i = 0; i < zox_tst_io_volume; i++) {
                strcpy(was[i].id, zox_tst_block_shift_id(world, blocks, voxels, i));
            }
        } else {
            rewind(file);
            zox_tst_check(load_chunk_voxels(world, file, voxels, blocks, zox_tst_io_depth), "session [%i] can't read the chunk", s);
        }
        int wrong = 0, air = 0;
        for (int i = 0; i < zox_tst_io_volume; i++) {
            if (was[i].id[0] && !realm_block_of_id(world, blocks, was[i].id, strlen(was[i].id))) {
                was[i].id[0] = 0;   // gone now is gone for good
            }
            const char* id = zox_tst_block_shift_id(world, blocks, voxels, i);
            wrong += strcmp(id, was[i].id) != 0;
            air += !id[0];
        }
        zox_tst_check(!wrong, "session [%i] has [%i] voxels that aren't their block", s, wrong);
        zox_tst_check(!s || (s < 3 ? air == last_air : air > last_air), "session [%i] has [%i] air, [%i] before", s, air, last_air);
        last_air = air;
        fclose(file);
        file = tmpfile();
        save_chunk_voxels(world, file, voxels, blocks);
        collapse_VoxelNode(&tree);
        dispose_ChunkBlocks(&list);
        zox_delete(realm);
    }
    fclose(file);
    free(was);
}

// tst: block_gone, the smallest of these: a chunk of 3 blocks saved, the middle one gone, the chunk loaded
//  - the first and last are still themselves (the last's number is another), the gone one's voxel is air
//  - run: bash bsh/tst.sh block_gone
void zox_tst_block_gone_check(ecs* world) {
    const char* const before[block_shift_blocks] = { "dirt", "stone", "sand" };
    const char* const after[block_shift_blocks] = { "dirt", "sand" };
    const entity first = zox_tst_block_shift_realm(world, before);
    VoxelNode tree;
    ChunkBlocks list = { 0 };
    create_VoxelNode(&tree);
    const chunk_voxels voxels = { &tree, &list };
    for (byte x = 0; x < 3; x++) {
        set_chunk_voxel(voxels, zox_tst_io_depth, (byte3) { x, 0, 0 }, x + 1, 0);
    }
    FILE* file = tmpfile();
    save_chunk_voxels(world, file, voxels, zox_get(first, BlockLinks));
    zox_delete(first);
    const entity realm = zox_tst_block_shift_realm(world, after);
    rewind(file);
    resize_ChunkBlocks(&list, 0);
    zox_tst_check(load_chunk_voxels(world, file, voxels, zox_get(realm, BlockLinks), zox_tst_io_depth), "the chunk can't be read");
    fclose(file);
    const char* expected[3] = { "block_dirt", "", "block_sand" };
    for (byte x = 0; x < 3; x++) {
        const char* now = zox_tst_block_shift_id(world, zox_get(realm, BlockLinks), voxels, x);
        zox_tst_check(!strcmp(now, expected[x]), "the [%s] loads as [%s], not [%s]", before[x], now, expected[x]);
    }
    collapse_VoxelNode(&tree);
    dispose_ChunkBlocks(&list);
    zox_delete(realm);
}

// tst: chunk_file_cut, a saved chunk's file that is cut or damaged is refused and never crashes (io/fun/list.c, io/sys/load.c)
//  - whole it loads as it was, 1 byte short its list and tree are whole still
//  - cut anywhere in its list and at half its tree it's refused, the tree as it was
//  - one without the mark (a file from before the list), or with an ID longer than one can be, is refused
//  - run: bash bsh/tst.sh chunk_file_cut
static byte zox_tst_io_load_cut(ecs* world, const byte* bytes, long size, const BlockLinks* blocks, VoxelNode* tree) {
    create_VoxelNode(tree);
    ChunkBlocks list = { 0 };
    FILE* file = tmpfile();
    fwrite(bytes, 1, size, file);
    rewind(file);
    const byte ok = load_chunk_voxels(world, file, (chunk_voxels) { tree, &list }, blocks, zox_tst_io_depth);
    fclose(file);
    dispose_ChunkBlocks(&list);
    return ok;
}

void zox_tst_chunk_file_cut_check(ecs* world) {
    const char* const names[block_shift_blocks] = { "dirt", "stone", "sand" };
    const entity realm = zox_tst_block_shift_realm(world, names);
    const BlockLinks* blocks = zox_get(realm, BlockLinks);
    VoxelNode original, loaded;
    ChunkBlocks list = { 0 };
    zox_tst_io_random_tree(&original, 3000, 4);
    for (ushort number = 0; number < 4; number++) {
        add_to_ChunkBlocks(&list, number);
    }
    FILE* file = tmpfile();
    save_chunk_voxels(world, file, (chunk_voxels) { &original, &list }, blocks);
    const long size = ftell(file);
    rewind(file);
    byte bytes[size];
    zox_tst_check(fread(bytes, 1, size, file) == (size_t) size, "couldn't read it back");
    fclose(file);
    zox_tst_check(zox_tst_io_load_cut(world, bytes, size, blocks, &loaded) && !zox_tst_io_differences(&original, &loaded), "whole it isn't what was saved");
    collapse_VoxelNode(&loaded);
    const int list_ends = zox_tst_list_begins + 3 + strlen("block_dirt") + strlen("block_stone") + strlen("block_sand");
    int taken = 0;
    for (int cut = 0; cut <= list_ends + 1; cut++) {
        taken += zox_tst_io_load_cut(world, bytes, cut, blocks, &loaded) || octree_is_open(loaded);
        collapse_VoxelNode(&loaded);
    }
    zox_tst_check(!taken, "[%i] of its cuts up to its tree were taken", taken);
    zox_tst_check(!zox_tst_io_load_cut(world, bytes, size / 2, blocks, &loaded) && !octree_is_open(loaded), "half of it was taken");
    collapse_VoxelNode(&loaded);
    zox_tst_check(!zox_tst_io_load_cut(world, bytes + zox_tst_list_begins, size - zox_tst_list_begins, blocks, &loaded), "one with no mark was taken");
    collapse_VoxelNode(&loaded);
    bytes[zox_tst_list_begins] = 255;
    zox_tst_check(!zox_tst_io_load_cut(world, bytes, size, blocks, &loaded), "an ID of 255 letters was taken");
    collapse_VoxelNode(&loaded);
    collapse_VoxelNode(&original);
    dispose_ChunkBlocks(&list);
    zox_delete(realm);
}

void zox_tsts_block_shifts() {
    zox_tst_add("block_gone", zox_tst_chunk_io_ready, zox_tst_block_gone_check, 30);
    zox_tst_set_setup("block_gone", NULL, 1);
    zox_tst_add("block_shifts", zox_tst_chunk_io_ready, zox_tst_block_shifts_check, 30);
    zox_tst_set_setup("block_shifts", NULL, 1);
    zox_tst_add("chunk_file_cut", zox_tst_chunk_io_ready, zox_tst_chunk_file_cut_check, 30);
    zox_tst_set_setup("chunk_file_cut", NULL, 1);
}
