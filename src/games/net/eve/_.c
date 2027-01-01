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

// the game's state changed (its core Dirty): a hosting player's room opens once it plays, every room closes at the end
void game_state_net_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GameState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GameState, state);
        const byte playing = state->value == zox_game_state_playing;
        const byte ended = state->value == zox_game_state_the_end;
        if (!playing && !ended) {
            continue;
        }
        // its players are its children
        entity players[16];
        uint count = 0;
        iter it2 = zox_children(world, e);
        while (zox_children_next(it2)) {
            for (int j = 0; j < it2.count; j++) {
                const entity child = it2.entities[j];
                if (count < 16 && (zox_has(child, NetHosting) || zox_valid(zox_get_link(world, child, NetLink)))) {
                    players[count++] = child;
                }
            }
        }
        for (uint j = 0; j < count; j++) {
            const entity player = players[j];
            const entity link = zox_get_link(world, player, NetLink);
            if (playing && zox_valid(link) && zox_has(link, NetNotReady)) {
                zox_remove(link, NetNotReady);
            }
            if (playing && zox_has(player, NetHosting) && !zox_valid(zox_get_link(world, player, NetLink))) {
                const entity realm = zox_get_link(world, e, RealmLink);
                if (!zox_valid(realm)) {
                    continue;
                }
                // named as its realm (realm.txt), else from its seed
                RealmInfo info = { 0 };
                const FolderPath* path = zox_get(realm, FolderPath);
                if (!path->value[0] || !load_realm_info(path->value, &info) || !info.name[0]) {
                    realm_default_name((uint) zox_getv(realm, Seed), info.name, sizeof(info.name));
                }
                const entity room = net_host(world, player, info.name);
                if (room) {
                    zox_set_parent(world, room, realm);     // its peers, and what stands for them, go with the realm
                }
            } else if (ended) {
                net_leave(world, player);
            }
        }
    }
}

void zox_events_gamesnet(ecs* world) {
    zox_on_add(net_room_taken_event, [none] networking.NetRoom);
    zox_on_add(net_joined_loading_event, [none] networking.NetJoined, [none] networking.NetPlayer);
    zox_on_add(game_state_net_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);
}
