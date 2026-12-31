// tst: network_edits_long, a realm of more blocks than a byte counts, shared
//  - as network_edits, a host and a client in one program. Their realms have the same 300 blocks, the client's in the other order
//  - the host edits one place with every one of them, more kinds than one message lists: the client has each as the block it is
//  - manual, run by hand: bash bsh/tst.sh network_edits_long
#define zox_tst_nedits_long_blocks 300

static byte zox_tst_nedits_long_stage = 0;
static entity zox_tst_nedits_long[zox_tst_nedits_long_blocks];

static byte3 zox_tst_nedits_long_at(int i) {
    return (byte3) { i & 15, i >> 4 & 15, i >> 8 };
}

byte zox_tst_network_edits_long_ready(ecs* world) {
    byte* stage = &zox_tst_nedits_long_stage;
    const int3 place = { 4, -1, 9 };
    if (*stage == 0) {
        zox_tst_nedits_begun(world, 3);
        BlockLinks lists[2] = { 0 };
        for (int i = 0; i < zox_tst_nedits_long_blocks; i++) {
            char id[block_id_max];
            snprintf(id, sizeof(id), "block_long_%i", i);
            zox_tst_nedits_long[i] = zox_new();
            zox_set_name(zox_tst_nedits_long[i], id);
            zox_add(zox_tst_nedits_long[i], Block);
        }
        for (int i = 0; i < zox_tst_nedits_long_blocks; i++) {
            add_to_BlockLinks(&lists[0], zox_tst_nedits_long[i]);
            add_to_BlockLinks(&lists[1], zox_tst_nedits_long[zox_tst_nedits_long_blocks - 1 - i]);
        }
        for (byte i = 0; i < 2; i++) {
            zox_set_ptr(zox_tst_nedits[i].realm, BlockLinks, lists[i]);
            dispose_BlockLinks(&lists[i]);
        }
        *stage = 1;
    } else if (*stage == 1) {
        zox_tst_waiting = "a client in the room";
        if (!zox_tst_nedits_joined(world, 1)) {
            return 0;
        }
        for (int i = 0; i < zox_tst_nedits_long_blocks; i++) {
            add_to_EditsNew(zox_getm(zox_tst_nedits[0].terrain, EditsNew), (NewEdit) { .place = place, .edit = {
                .block = zox_tst_nedits_long[i], .position = zox_tst_nedits_long_at(i) } });
        }
        *stage = 2;
    } else {
        zox_tst_waiting = "every edit on the client";
        int there = 0, wrong = 0;
        for (int i = 0; i < zox_tst_nedits_long_blocks; i++) {
            ChunkEdit edit;
            if (terrain_edit_at(world, zox_tst_nedits[1].terrain, place, zox_tst_nedits_long_at(i), &edit)) {
                there++;
                wrong += edit.block != zox_tst_nedits_long[i];
            }
        }
        zox_tst_progress(there);
        zox_tst_check(!wrong, "[%i] edits are of another block on the client", wrong);
        return wrong || there == zox_tst_nedits_long_blocks;
    }
    return 0;
}
