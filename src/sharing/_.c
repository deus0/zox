/*
 * +------------------------------------------------------------------+
 * | Zox Module: Sharing                                              |
 * |                                                                  |
 * |  Things - Who runs them - Copies - Told and heard                |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *  - a definition is marked Shared, a prefab share_kind, a thing share as it's spawned. The rest is done here (doc/modules/sharing.md)
 *  - what changes is noted as it's made (fun/notes.c) and written for each peer once a frame (fun/tell.c)
 *  - what comes is made and changed at the frame's end (fun/hear.c), if share_takes says so
 *  - a peer is an entity with SharePeer. How its entries get there is its net's (net/)
 */
#include "com/_.c"
#include "fun/_.c"
#include "eve/changed.c"
#include "sys/_.c"
#include "eve/_.c"
#ifndef zox_disable_net
    #include "net/_.c"
#endif
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_sharing(ecs* world) {
    zox_module(sharing);
    zox_components_sharing(world);
    zox_systems_sharing(world);
    zox_events_sharing(world);
#ifndef zox_disable_net
    zox_add_module(sharingnet);
#endif
#ifdef zox_tests
    zox_tsts_sharing(world);
#endif
}
