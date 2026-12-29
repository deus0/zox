// land round each peer in a host's room, as there is round its own player: what's near a peer is run here
//  - from the first place heard of it, and only as far as things are told of. Without this one on a peer nothing else breaks: a host whose
//    players run their own land won't have it
//  - its Position3D is sharing's (sharing/net/sys/place.c), and TerrainLink says which land that's in
#define zox_net_land_far (share_near_distance + share_near_margin + 1)     // chunk columns round it, what's told of and one more

void net_peer_land_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NetTick);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(NetTick, tick);
        const entity room = zox_get_parent(world, e);
        if (!tick->value || zox_valid(zox_get_link(world, e, TerrainLink)) || !zox_valid(room) || !zox_has(room, NetRoom)) {
            continue;
        }
        const entity realm = zox_get_parent(world, room);
        const entity terrain = zox_valid(realm) ? zox_get_link(world, realm, TerrainLink) : 0;
        if (!zox_valid(terrain) || zox_has(terrain, Loading)) {
            continue;
        }
        zox_link(world, e, TerrainLink, terrain);
        prefab_add_streamer(world, e);
        zox_setv(e, StreamerLevel, stream_level_tunk);
        zox_setv(e, StreamerFar, zox_net_land_far);
        zox_link(world, e, StreamLink, terrain);
    }
    zox_sys_on_end();
} zoxd_system(net_peer_land_system);
