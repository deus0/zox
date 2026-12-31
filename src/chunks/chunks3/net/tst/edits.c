// tst: network_edits, block edits through a room: everyone has the same, the host's word where two differ, one joining late too
//  - bare: a room and two net players in one program, each in a realm of its own with a terrain that has no chunks. The second realm has a
//    block less than the others
//  - one the host makes reaches a client, and one a client makes the host and the client itself: it's kept there as the host says it
//  - the host and a client edit one block at once: all have the host's last word
//  - a client that joins later is told all of 1000 places, those with a block it hasn't left out and the rest there
//  - a client says nothing of what followed by a rule. A chunk that isn't there: they wait for it on every machine
//  - run: bash bsh/tst.sh network_edits
#define zox_tst_nedits_places 1000

typedef struct {
    entity realm, terrain, link;
} zox_tst_nedits_machine;
static zox_tst_nedits_machine zox_tst_nedits[3];       // the host, a client, one that's late
static entity zox_tst_nedits_blocks[3];
static byte zox_tst_nedits_stage = 0;
static double zox_tst_nedits_began;

static void zox_tst_nedits_spawn(ecs* world, zox_tst_nedits_machine* m, byte blocks_count) {
    m->realm = zox_new();
    BlockLinks blocks = { 0 };
    for (byte i = 0; i < blocks_count; i++) {
        add_to_BlockLinks(&blocks, zox_tst_nedits_blocks[i]);
    }
    zox_set_ptr(m->realm, BlockLinks, blocks);
    dispose_BlockLinks(&blocks);
    m->terrain = zox_new();
    zox_setv(m->terrain, NodeDepth, 4);
    zox_setv(m->terrain, BlockScale, 0.5f);
    ChunkLinks chunks = { .value = create_int3_hashmap(1) };
    zox_set_ptr(m->terrain, ChunkLinks, chunks);
    dispose_ChunkLinks(&chunks);
    zox_link(world, m->terrain, BlockManagerLink, m->realm);
    zox_link(world, m->realm, TerrainLink, m->terrain);
    terrain_keep_edits(world, m->terrain);
}

static void zox_tst_nedits_make(ecs* world, byte machine, int3 place, byte block, byte data) {
    add_to_EditsNew(zox_getm(zox_tst_nedits[machine].terrain, EditsNew), (NewEdit) { .place = place, .edit = {
        .block = block ? zox_tst_nedits_blocks[block - 1] : 0, .position = { 1, 2, 15 }, .data = data, .placer = 3 } });
}

// if a machine's last word on a place is this block with this data
static byte zox_tst_nedits_has(ecs* world, byte machine, int3 place, byte block, byte data) {
    ChunkEdit edit;
    return terrain_edit_at(world, zox_tst_nedits[machine].terrain, place, (byte3) { 1, 2, 15 }, &edit) && edit.data == data &&
        edit.block == (block ? zox_tst_nedits_blocks[block - 1] : 0);
}

static byte zox_tst_nedits_all_have(ecs* world, int3 place, byte block, byte data) {
    return zox_tst_nedits_has(world, 0, place, block, data) && zox_tst_nedits_has(world, 1, place, block, data);
}

// 1 once a client is in the room
static byte zox_tst_nedits_joined(ecs* world, byte machine) {
    zox_tst_nedits_machine* m = &zox_tst_nedits[machine];
    if (!m->link) {
        m->link = spawn_net_player(world, 0, (byte4) { 0, 0, 0, 0 }, 0);
        zox_set_parent(world, m->link, m->realm);
        return 0;
    }
    const entity host = net_host_connection(world, m->link);
    if (zox_getv(m->link, SocketLink) >= 0 && !zox_getv(host, TargetNetPort)) {
        const int port = zox_getv(zox_tst_nedits[0].link, NetPort);
        zox_setv(host, TargetNetAddress, ((byte4) { 127, 0, 0, 1 }));
        zox_setv(host, TargetNetPort, port);
        zox_setv(host, NetLastSeen, zox_net_clock());
        net_send_join(world, m->link, (byte4) { 127, 0, 0, 1 }, port, 70 + machine);
    }
    return zox_has(m->link, NetJoined);
}

// the blocks, the three realms and the first one's room
//  - last_has: how many of the blocks the last one's realm has
static void zox_tst_nedits_begun(ecs* world, byte last_has) {
    zox_tst_network_begin();
    for (byte i = 0; i < 3; i++) {
        char id[block_id_max];
        snprintf(id, sizeof(id), "block_edits_%i", i);
        zox_tst_nedits_blocks[i] = zox_new();
        zox_set_name(zox_tst_nedits_blocks[i], id);
        zox_add(zox_tst_nedits_blocks[i], Block);
    }
    for (byte i = 0; i < 3; i++) {
        zox_tst_nedits_spawn(world, &zox_tst_nedits[i], i == 2 ? last_has : 3);
    }
    zox_tst_nedits[0].link = net_host(world, zox_new(), "Edits");
    zox_set_parent(world, zox_tst_nedits[0].link, zox_tst_nedits[0].realm);
}

byte zox_tst_network_edits_ready(ecs* world) {
    byte* stage = &zox_tst_nedits_stage;
    const int3 a = { -3000, 7, 2 }, b = { 0, 0, 0 }, c = { 1, 0, 0 }, d = { 2, 0, 0 };
    if (*stage == 0) {
        zox_tst_nedits_begun(world, 2);
        *stage = 1;
    } else if (*stage == 1) {
        zox_tst_waiting = "a client in the room";
        if (!zox_tst_nedits_joined(world, 1)) {
            return 0;
        }
        zox_tst_nedits_make(world, 0, a, 2, 5);
        zox_tst_nedits_make(world, 1, b, 3, 6);
        NewEdit rule = { .place = d, .rule = 1 };
        add_to_EditsNew(zox_getm(zox_tst_nedits[1].terrain, EditsNew), rule);
        *stage = 2;
    } else if (*stage == 2) {
        zox_tst_waiting = "each one's edit on both";
        if (!zox_tst_nedits_all_have(world, a, 2, 5) || !zox_tst_nedits_all_have(world, b, 3, 6)) {
            return 0;
        }
        zox_tst_check(!terrain_edits_at(world, zox_tst_nedits[0].terrain, d), "a client told what followed by a rule");
        ChunkEdit edit = { 0 };
        terrain_edit_at(world, zox_tst_nedits[0].terrain, b, (byte3) { 1, 2, 15 }, &edit);
        zox_tst_check(edit.state & chunk_edit_waits && !edit.placer, "the client's edit doesn't wait for its chunk, or is a player's of the host's");
        zox_tst_nedits_make(world, 0, c, 1, 1);
        zox_tst_nedits_make(world, 1, c, 0, 0);
        *stage = 3;
    } else if (*stage == 3) {
        zox_tst_waiting = "the host's word on what both edited";     // the client's came after: it's the last
        if (!zox_tst_nedits_all_have(world, c, 0, 0)) {
            return 0;
        }
        for (int i = 0; i < zox_tst_nedits_places; i++) {
            zox_tst_nedits_make(world, 0, (int3) { i % 40, 1 + i / 1600, i / 40 }, 1 + i % 3, i % 200);
        }
        *stage = 4;
    } else if (*stage == 4) {
        zox_tst_waiting = "the late one in the room";
        if (!zox_tst_nedits_joined(world, 2)) {
            return 0;
        }
        zox_tst_nedits_began = zox_net_clock();
        *stage = 5;
    } else {
        zox_tst_waiting = "all of the places on both";
        int there = 0, wrong = 0;
        for (int i = 0; i < zox_tst_nedits_places; i++) {
            const int3 place = { i % 40, 1 + i / 1600, i / 40 };
            const byte knows = i % 3 != 2;
            there += zox_tst_nedits_has(world, 1, place, 1 + i % 3, i % 200) && (!knows || zox_tst_nedits_has(world, 2, place, 1 + i % 3, i % 200));
            wrong += !knows && terrain_edits_at(world, zox_tst_nedits[2].terrain, place);
        }
        zox_tst_progress(there);
        zox_tst_check(!wrong, "[%i] edits of a block the realm hasn't are there", wrong);
        if (wrong) {
            return 1;
        }
        return there == zox_tst_nedits_places && zox_tst_nedits_has(world, 2, a, 2, 5) && zox_tst_nedits_has(world, 2, c, 0, 0);
    }
    return 0;
}

void zox_tst_network_edits_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] network_edits one who joins has [%i] places in [%.2f] seconds", zox_tst_nedits_places,
        zox_net_clock() - zox_tst_nedits_began);
}
