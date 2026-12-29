#define net_players_columns 30
#define net_players_margin 6    // over and under the rows, scaled by ui_scale

// a line of it, its row from the top
static entity spawn_net_players_line(ecs* world, entity list, const char* text, int row, int row_height, byte font_size, entity style) {
    const entity e = spawn_text(world, prefab_text, list, (int2) { 0, -net_players_margin * ui_scale - row_height * row - row_height / 2 }, (float2) { 0.5f, 1 },
        font_size, zox_alignment_centre, byte2_zero, text, style_font(world, style), style_font_outline(world, style));
    zox_setv(e, Layer, get_game_overlay_layer() + 1);
    return e;
}

static void spawn_net_player_row(ecs* world, entity list, entity who, const char* name, byte hosts, byte is_own, int row, int row_height,
    byte font_size)
{
    char text[net_player_name_max + 16];
    snprintf(text, sizeof(text), "%.*s%s%s", net_players_columns - 13, name, hosts ? " - host" : "", is_own ? " - you" : "");
    const entity e = spawn_net_players_line(world, list, text, row, row_height, font_size, zox_id(Button));
    zox_add(e, NetPlayerRow);
    zox_link(world, e, NetPlayerRowLink, who);
}

// who's in a player's room: its name, the player, those beside it on this machine, then its peers
entity spawn_net_players(ecs* world, entity player, entity canvas, entity room) {
    entity peers[zox_net_peers_max];
    const uint count = net_peers(world, room, peers, zox_net_peers_max);
    entity beside[max_players];
    const uint here = net_players_beside(world, player, beside, max_players);
    const entity opened = zox_has(room, NetRoom) ? zox_get_link(world, room, NetLink) : 0;
    const byte font_size = zox_huds_element_font_size * ui_scale;
    const int row_height = font_size + 6 * ui_scale;
    const int2 size = { int_min(net_players_columns * font_size, zox_getv(canvas, LayoutSize).x - 8 * ui_scale), row_height * (count + here + 2) + net_players_margin * 2 * ui_scale };
    const entity e = spawn_styled_panel(world, canvas, int2_zero, size, zox_id(Header), 4);
    zox_add(e, NetPlayersList);
    zox_setv(e, Layer, get_game_overlay_layer());
    spawn_net_players_line(world, e, zox_has(room, ZoxName) ? zox_getv(room, ZoxName) : "", 0, row_height, font_size, zox_id(Header));
    char name[net_player_name_max];
    net_player_name(world, player, name);
    spawn_net_player_row(world, e, player, name, player == opened, 1, 1, row_height, font_size);
    for (uint i = 0; i < here; i++) {
        net_player_name(world, beside[i], name);
        spawn_net_player_row(world, e, beside[i], name, beside[i] == opened, 0, i + 2, row_height, font_size);
    }
    for (uint i = 0; i < count; i++) {
        net_peer_name(world, peers[i], name);
        spawn_net_player_row(world, e, peers[i], name, zox_getv(peers[i], NetPeerId) == zox_net_host_peer, 0, here + i + 2, row_height, font_size);
    }
    return e;
}
