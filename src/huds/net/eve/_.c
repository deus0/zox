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

void zox_events_hudsnet(ecs* world) {
    zox_observer(net_news_event, EcsOnSet, [in] networking.NetNews);
}
