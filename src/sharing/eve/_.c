#include "destroyed.c"
#include "roots.c"

static void share_identify_asked(iter* it) {
    zox_sys_world();
    zox_enable(zox_id(share_identify_system));
}

static void share_hear_asked(iter* it) {
    zox_sys_world();
    zox_enable(zox_id(share_hear_system));
}

void zox_events_sharing(ecs* world) {
    zox_observe_disabled(on_destroyed_ShareNotes, EcsOnRemove, [out] sharing.ShareNotes);
    zox_observe_disabled(on_destroyed_SharePeer, EcsOnRemove, [out] sharing.SharePeer);
    zox_observe_disabled(share_identify_asked, EcsOnAdd, [none] sharing.ShareIdentify);
    zox_observe_disabled(share_hear_asked, EcsOnAdd, [none] sharing.ShareHearing);
    zox_observe_disabled(share_root_added, EcsOnAdd, [none] sharing.SharedRoot);
    zox_observe_disabled(share_root_removed, EcsOnRemove, [none] sharing.SharedRoot);
}
