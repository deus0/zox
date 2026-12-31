static const char* net_news_texts[] = {
    [net_news_hosts] = "You host now",
    [net_news_other_host] = "Another player hosts now",
    [net_news_kept] = "You host, saved as a new realm",
    [net_news_not_kept] = "You host, but it isn't saved",
    [net_news_gone] = "The room is gone",
};

// a room's host is gone or changed: a toast says so to its player. One left with no room is back at the rooms' menu, that closed as it was
//  welcomed
void net_news_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NetNews);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(NetNews, news);
        const entity canvas = zox_get_link(world, e, CanvasLink);
        if (news->value == net_news_gone && zox_valid(canvas) && !zox_get_child_by_id(world, canvas, zox_id(MenuMultiplayer))) {
            spawn_menu_multiplayer(world, e, canvas, net_browse(world, e));
        }
        spawn_toast(world, canvas, net_news_texts[news->value]);
    }
}

void net_pause_label_event(iter* it) {
    zox_sys_world();
    char text[96];
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (!net_room_label_text(world, zox_players[0], text, sizeof(text))) {
            continue;
        }
        const byte font_size = zox_huds_element_font_size * ui_scale;
        const entity label = spawn_text(world, prefab_text, e, (int2) { 0, -font_size }, (float2) { 0.5f, 0 }, font_size,
            zox_alignment_centre, byte2_single(2 * ui_scale), text, style_font(world, zox_id(Header)), style_font_outline(world, zox_id(Header)));
        zox_set_unique_name(label, "net_room_label");
        zox_add(label, NetRoomLabel);
    }
}

// welcomed into a room: its player's multiplayer menu closes, as the realm loads
void net_joined_menu_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity player = zox_get_link(world, e, NetLink);
        net_menu_close(world, zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0, zox_id(MenuMultiplayer));
    }
}

void zox_events_hudsnet(ecs* world) {
    zox_on_add(net_pause_label_event, [none] huds.MenuPaused);
    zox_on_add(net_joined_menu_event, [none] networking.NetJoined, [none] networking.NetPlayer);
    zox_observer(net_news_event, EcsOnSet, [in] networking.NetNews);
}
