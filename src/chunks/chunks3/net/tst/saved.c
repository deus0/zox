// tst: network_edits_saved, a realm's edits are there when it's opened again, for the host and for one who joins
//  - bare: as network_edits (edits.c), the host's realm with a folder. Three edits are made, one of them a client's in a chunk the host
//    hasn't, and saved. The realm goes and is made again, its blocks in another order
//  - a client that joins it is told all three
//  - a chunk made from its seed gets its edit. One from its own file only what had waited: the file has the rest
//  - run: bash bsh/tst.sh network_edits_saved
static byte zox_tst_nsaved_stage = 0, zox_tst_nsaved_first = 0;

#define zox_tst_nsaved_none ((entity) -1)

static void zox_tst_nsaved_blocks(ecs* world, byte first) {
    zox_tst_nsaved_first = first;
    for (byte i = 0; i < 3; i++) {
        char id[block_id_max];
        snprintf(id, sizeof(id), "block_edits_%i", i);
        const entity e = zox_new();
        zox_set_name(e, id);
        zox_add(e, Block);
        zox_tst_nedits_blocks[i] = e;
    }
}

// a realm with them in its order (zox_tst_nsaved_first), the host's in the test's folder
static void zox_tst_nsaved_spawn(ecs* world, byte machine) {
    zox_tst_nedits_machine* m = &zox_tst_nedits[machine];
    entity named[3];
    memcpy(named, zox_tst_nedits_blocks, sizeof(named));
    for (byte i = 0; i < 3; i++) {
        zox_tst_nedits_blocks[(i + zox_tst_nsaved_first) % 3] = named[i];
    }
    zox_tst_nedits_spawn(world, m, 3);
    memcpy(zox_tst_nedits_blocks, named, sizeof(named));
    if (!machine) {
        char* folder = strdup(zox_tst_path("realm"));
        zox_mkdirs(folder);
        set_FolderPath(world, m->realm, folder);
        free(folder);
    }
}

// what's queued in a chunk of the host's as it's made at a place: the block, zox_tst_nsaved_none if nothing
static entity zox_tst_nsaved_chunk(ecs* world, int3 place, byte loaded) {
    const entity e = zox_ins(world, prefab_chunk_textured);
    zox_set_parent(world, e, zox_tst_nedits[0].terrain);
    zox_setv(e, ChunkPosition, place);
    zox_setv(e, NodeDepth, 4);
    if (loaded) {
        zox_add(e, Loaded);
    }
    zox_add(e, Generating);
    zox_remove(e, Generating);
    const VoxelNodeQueue* queue = zox_get(e, VoxelNodeQueue);
    const entity value = queue->count ? queue->ptr[0].value : zox_tst_nsaved_none;
    zox_delete(e);
    return value;
}

static byte zox_tst_network_edits_saved_ready(ecs* world) {
    byte* stage = &zox_tst_nsaved_stage;
    const int3 a = { 4, 0, -1 }, b = { 5, 0, 0 }, c = { 6, 0, 0 };
    if (*stage == 0) {
        zox_tst_network_begin();
        zox_tst_nsaved_blocks(world, 0);
        zox_tst_nsaved_spawn(world, 0);
        zox_tst_nedits_make(world, 0, a, 2, 5);
        zox_tst_nedits_make(world, 0, b, 3, 6);
        zox_tst_nedits_make(world, 0, c, 1, 7);
        zox_getm(zox_tst_nedits[0].terrain, EditsNew)->value[2].edit.state = chunk_edit_came;
        *stage = 1;
    } else if (*stage == 1) {
        zox_tst_waiting = "the edits saved";
        for (byte i = 0; i < 3; i++) {
            const entity kept = terrain_edits_at(world, zox_tst_nedits[0].terrain, i == 0 ? a : i == 1 ? b : c);
            if (!kept || zox_has(kept, EditsUnsaved)) {
                return 0;
            }
        }
        zox_delete(zox_tst_nedits[0].terrain);
        zox_delete(zox_tst_nedits[0].realm);
        *stage = 2;
    } else if (*stage == 2) {
        zox_tst_waiting = "the realm gone";
        if (zox_alive(zox_tst_nedits[0].realm) || zox_alive(zox_tst_nedits[0].terrain)) {
            return 0;
        }
        for (byte i = 0; i < 3; i++) {
            if (zox_alive(zox_tst_nedits_blocks[i])) {
                zox_delete(zox_tst_nedits_blocks[i]);
            }
        }
        zox_tst_nsaved_blocks(world, 1);
        zox_tst_nsaved_spawn(world, 0);
        zox_tst_nsaved_spawn(world, 1);
        zox_tst_nedits[0].link = net_host(world, zox_new(), "Saved");
        zox_set_parent(world, zox_tst_nedits[0].link, zox_tst_nedits[0].realm);
        *stage = 3;
    } else {
        zox_tst_waiting = "a client in the room, and the edits on both";
        return zox_tst_nedits_joined(world, 1) && zox_tst_nedits_all_have(world, a, 2, 5) && zox_tst_nedits_all_have(world, b, 3, 6) &&
            zox_tst_nedits_all_have(world, c, 1, 7);
    }
    return 0;
}

static void zox_tst_network_edits_saved_check(ecs* world) {
    const int3 a = { 4, 0, -1 }, b = { 5, 0, 0 }, c = { 6, 0, 0 };
    const entity seeded = zox_tst_nsaved_chunk(world, a, 0), loaded = zox_tst_nsaved_chunk(world, b, 1);
    const entity waited = zox_tst_nsaved_chunk(world, c, 1), again = zox_tst_nsaved_chunk(world, c, 1);
    zox_tst_check(seeded == zox_tst_nedits_blocks[1], "a chunk from its seed got [%i], not its edit's block", seeded);
    zox_tst_check(loaded == zox_tst_nsaved_none, "a chunk from its file got [%i], an edit it had", loaded);
    zox_tst_check(waited == zox_tst_nedits_blocks[0], "a chunk from its file got [%i], not the edit that waited for it", waited);
    zox_tst_check(again == zox_tst_nsaved_none, "the edit that waited was put in twice");
}
