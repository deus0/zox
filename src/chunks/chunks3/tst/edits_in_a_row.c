// tst: edits_in_a_row, a chunk edited two frames running is seen edited after both (VoxelNodePostDirty, sys/states.c)
//  - the first's mark cleared took the second's with it: its block models never spawned (a block placed as water flows)
//  - run: bash bsh/tst.sh edits_in_a_row
static entity zox_tst_eiar_chunk = 0;
static byte zox_tst_eiar_frame = 0;

static byte zox_tst_edits_in_a_row_ready(ecs* world) {
    if (!zox_tst_eiar_chunk) {
        zox_tst_eiar_chunk = zox_new();
        zox_add(zox_tst_eiar_chunk, Chunk3);
        return 0;
    }
    const entity e = zox_tst_eiar_chunk;
    if (++zox_tst_eiar_frame <= 5) {
        if (zox_tst_eiar_frame == 1) {
            zox_add(e, VoxelNodeDirty);     // one alone first: its tables are new, its marks all pass in a frame
        }
        return 0;
    }
    const byte frame = zox_tst_eiar_frame - 5;
    if (frame <= 2) {
        zox_add(e, VoxelNodeDirty);     // two edits, a frame apart
    }
    if (frame == 2 || frame == 3) {
        zox_tst_check(zox_has(e, VoxelNodePostDirty), "edit [%i] wasn't seen the frame after it", frame - 1);
    }
    if (frame == 3 || frame == 4) {
        zox_tst_check(zox_has(e, ChunkUpdate), "edit [%i] has no update two frames after it", frame - 2);
    }
    return frame == 5;
}

static void zox_tst_edits_in_a_row_check(ecs* world) {
    const entity e = zox_tst_eiar_chunk;
    zox_tst_check(!zox_has(e, VoxelNodeDirty) && !zox_has(e, VoxelNodePostDirty) && !zox_has(e, ChunkUpdate), "its marks weren't cleared");
    zox_delete(e);
}

void zox_tsts_edits_in_a_row(ecs* world) {
    (void) world;
    zox_tst_add("edits_in_a_row", zox_tst_edits_in_a_row_ready, zox_tst_edits_in_a_row_check, 10);
}
