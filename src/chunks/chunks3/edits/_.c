/*
 * +------------------------------------------------------------------+
 * | Zox Module: Chunks3 Edits                                        |
 * |                                                                  |
 * |  Blocks Edited - Kept by Place - Made Again - Their File         |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *  An edit is an act: a block broken or placed by whoever did it, or one switched (a door, a gravity cube, a chest). What only follows
 *  from one by a rule (water flowing, a door's other half going) every machine makes for itself, and isn't one.
 *
 *      - a terrain keeps them by a chunk's place, the last one of each block (ChunkEdits, on an entity a place). They're there with their chunk
 *          or without it: one that's made again gets them again (eve/made.c)
 *      - new ones wait on the terrain (EditsNew) for a frame's order: collected (sys/collect.c), shared (chunks3/net), kept (sys/keep.c)
 *      - a realm with a folder has them in a file each place, edits_x_y_z.dat (fun/file.c)
 *      - its chunk's own file is how the chunk is. These are what others are told of, and what one who takes over begins with
 *
 *  doc/modules/saves.md, doc/plans/net_sync.md
 */
#include "com/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "eve/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_chunks3edits(ecs* world) {
    zox_module(chunks3edits);
    zox_components_chunks3edits(world);
    set_prefabs_chunks3edits(world);
    zox_events_chunks3edits(world);
    zox_systems_chunks3edits(world);
#ifdef zox_tests
    zox_tsts_chunks3edits();
#endif
}
