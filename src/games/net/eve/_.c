// a room is taken over: its realm is kept from now on (fun/_.c), and its player is told
void net_room_taken_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity realm = zox_get_parent(world, e);
        if (!zox_getv(e, NetRoomTurn) || !zox_valid(realm) || !zox_has(realm, Realm) || !zox_has(realm, FolderPath)) {
            continue;
        }
        const byte kept = net_room_keep(world, e, realm);
        if (!kept) {
            zox_loge("the room's realm couldn't get a save folder, nothing after is saved");
        }
        net_news(world, e, kept ? net_news_kept : net_news_not_kept);
    }
}

// one who joins from the menu has nothing to host till its game plays (game_state_net_event)
void net_joined_loading_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (net_player_loading(world, zox_get_link(world, e, NetLink))) {
            zox_add(e, NetNotReady);
        }
    }
}

void zox_events_gamesnet(ecs* world) {
    zox_on_add(net_room_taken_event, [none] networking.NetRoom);
    zox_on_add(net_joined_loading_event, [none] networking.NetJoined, [none] networking.NetPlayer);
}
