// tst: network_not_ready, a client whose game is still loading doesn't host the room it's in, and isn't left in one that's gone
//  - bare, in one program: a room and a player whose game loads. In the room it isn't ready, once its game plays it is
//  - loading again, no realm heard of, the host goes and nobody takes over: it's out, and in the next room it joins
//  - run: bash bsh/tst.sh network_not_ready
static byte zox_tst_not_ready_stage = 0;
static entity zox_tst_not_ready_game, zox_tst_not_ready_player, zox_tst_not_ready_hosts[2], zox_tst_not_ready_rooms[2];

static void zox_tst_not_ready_state(ecs* world, byte state) {
    zox_setv(zox_tst_not_ready_game, GameState, state);
    zox_setv(zox_tst_not_ready_game, GameStateTarget, state);
    zox_add(zox_tst_not_ready_game, Dirty);
}

// 1 once it's in this one of the rooms
static byte zox_tst_not_ready_joined(ecs* world, entity link, byte room) {
    const entity host = net_host_connection(world, link);
    if (host && zox_getv(link, SocketLink) >= 0 && !zox_getv(host, TargetNetPort)) {
        NetRoomInfo info = { .ip = { 127, 0, 0, 1 }, .port = zox_getv(zox_tst_not_ready_rooms[room], NetPort), .name = "Ready" };
        net_join_room(world, link, info, 5);
    }
    return zox_has(link, NetJoined) && zox_getv(link, NetRoomId) == zox_getv(zox_tst_not_ready_rooms[room], NetRoomId);
}

static byte zox_tst_network_not_ready_ready(ecs* world) {
    byte* stage = &zox_tst_not_ready_stage;
    if (*stage == 0) {
        zox_tst_network_begin();
        const entity game = zox_tst_not_ready_game = zox_new();
        zox_add(game, Game);
        zox_setv(game, GameState, zox_game_loading_realm);
        const entity player = zox_tst_not_ready_player = zox_new();
        zox_set_parent(world, player, game);
        zox_set_link(world, player, GameLink, game);
        for (byte i = 0; i < 2; i++) {
            zox_tst_not_ready_hosts[i] = zox_new();
            zox_tst_not_ready_rooms[i] = net_host(world, zox_tst_not_ready_hosts[i], "Ready");
        }
        net_browse(world, player);
        *stage = 1;
        return 0;
    }
    const entity link = zox_get_link(world, zox_tst_not_ready_player, NetLink);
    if (!zox_valid(link)) {
        zox_tst_check(0, "its net player is gone");
        return 1;
    }
    if (*stage == 1) {
        zox_tst_waiting = "the player in the room";
        if (!zox_tst_not_ready_joined(world, link, 0)) {
            return 0;
        }
        zox_tst_check(zox_has(link, NetNotReady), "its game loads, and it's ready to host");
        zox_tst_not_ready_state(world, zox_game_state_playing);
        zox_tst_check(!zox_has(link, NetNotReady), "its game plays, and it isn't ready to host");
        zox_setv(zox_tst_not_ready_game, GameState, zox_game_state_paused);
        zox_remove(link, NetJoined);
        zox_add(link, NetJoined);
        zox_tst_check(!zox_has(link, NetNotReady), "back in the room with its menu open it isn't ready to host");
        zox_setv(zox_tst_not_ready_game, GameState, zox_game_loading_realm);
        zox_add(link, NetNotReady);
        net_leave(world, zox_tst_not_ready_hosts[0]);
        *stage = 2;
    } else if (*stage == 2) {
        zox_tst_waiting = "it to hear that the host left";
        if (!zox_has(link, NetHostLost)) {
            return 0;
        }
        zox_setv(link, NetHostLost, zox_net_clock() - 60);     // nobody took over in all their turns
        *stage = 3;
    } else {
        zox_tst_waiting = "it to be out, then in the other room";
        zox_tst_check(!zox_has(link, NetRoom), "it hosts, with nothing to");
        return zox_has(link, NetRoom) || (!zox_has(link, NetHostLost) && zox_tst_not_ready_joined(world, link, 1));
    }
    return 0;
}
