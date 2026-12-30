#include "receive.c"
#include "send.c"
#include "place.c"
#include "keep_time.c"

void zox_systems_sharingnet(ecs* world) {
    zox_system(
        net_keeps_time_system,
        zoxp_update,
        [none] apps.App || [none] realms.Realm
    );
    zox_system(
        share_place_system,
        zoxp_update,
        [in] networking.NetPosition,
        [out] transforms3.Position3D
    );
    zox_system(
        share_receive_system,
        zoxp_update,
        [in] networking.NetEntries,
        [in] networking.NetJournalHeard,
        [in] networking.NetLooseHeard,
        [out] sharing.SharePeer
    );
    zox_system(
        share_send_system,
        zoxp_update,
        [out] sharing.SharePeer,
        [out] networking.NetJournal,
        [in] networking.NetJournalSent,
        [out] networking.NetLoose
    );
}
