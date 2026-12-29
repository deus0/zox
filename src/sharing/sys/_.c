#include "tell.c"
#include "moves.c"
#include "steer.c"
#include "identify.c"
#include "hear.c"

void zox_systems_sharing(ecs* world) {
    // all on workers. Notes are written as commands land, which is at a merge, and read between two of them (ShareUpdate): what comes
    //  meanwhile is noted apart. In this order, as tags that follow each other are (doc/engine/states.md)
    zox_system(
        share_tell_system,
        zoxp_update,
        [out] sharing.SharePeer
    );
    zox_system(
        share_update_system,
        zoxp_update,
        [none] sharing.ShareUpdate
    );
    zox_system(
        share_dirty_system,
        zoxp_update,
        [out] sharing.ShareNotes,
        [none] sharing.ShareDirty,
        [none] !sharing.ShareUpdate,
        [none] !core.Loading
    );
    // what moves, by the same rule: a thing says how it goes, the peers read that the frame after, then it may say more
    zox_system(
        share_moved_tell_system,
        zoxp_update,
        [out] sharing.SharePeer
    );
    zox_system(
        share_moved_system,
        zoxp_update,
        [none] sharing.ShareMoved
    );
    zox_system(
        share_often_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [out] sharing.ShareOften,
        [out] sharing.ShareNotes,
        [none] !sharing.ShareMoved,
        [none] !core.Loading
    );
    zox_system(
        share_moved_hear_system,
        zoxp_update,
        [out] sharing.SharePeer
    );
    // before physics takes a step, by the forces it steps with. What has none is moved
    zox_system(
        share_steer_system,
        zoxp_update,
        [in] sharing.SteerTo,
        [out] transforms3.Position3D,
        [in] physics3.Velocity3D,
        [out] physics3.Acceleration3D,
        [none] !core.Loading
    );
    zox_system(
        share_steer_bare_system,
        zoxp_update,
        [in] sharing.SteerTo,
        [out] transforms3.Position3D,
        [none] !physics3.Acceleration3D,
        [none] !core.Loading
    );
    // both off till there's something for them, so an idle frame has no merge for them (as saves' save_identify_system)
    zox_system_immediate(
        share_identify_system,
        zoxp_writable,
        0
    );
    zox_system_immediate(
        share_hear_system,
        zoxp_writable,
        0
    );
    zox_disable(zox_id(share_identify_system));
    zox_disable(zox_id(share_hear_system));
}
