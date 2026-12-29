// whether a list still has a row for each in the room and nobody else's
static byte net_players_listed(ecs* world, entity player, entity list, entity room) {
    entity peers[zox_net_peers_max], beside[max_players];
    uint rows = 0;
    byte left = 0;
    zox_each_child(world, list, zox_id(NetPlayerRow), row) {
        left |= !zox_valid(zox_get_link(world, row, NetPlayerRowLink));
        rows++;
    }
    return !left && rows == net_peers(world, room, peers, zox_net_peers_max) + net_players_beside(world, player, beside, max_players) + 1;
}

// who's in a player's room while its action is held, listed again as one comes or goes
void net_players_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceButton);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZeviceButton, button);
        const entity player = get_input_action_player(world, e);
        const entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
        if (!zox_valid(canvas)) {
            continue;
        }
        const entity room = devices_get_pressed(button->value) ? net_room_of(world, player) : 0;
        const entity list = zox_get_child_by_id(world, canvas, zox_id(NetPlayersList));
        if (list && room && net_players_listed(world, player, list, room)) {
            continue;
        }
        if (list) {
            zox_delete(list);
        }
        if (room) {
            spawn_net_players(world, player, canvas, room);
        }
    }
    zox_sys_on_end();
} zoxd_system(net_players_system);
