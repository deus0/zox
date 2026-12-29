static const char* net_news_texts[] = {
    [net_news_hosts] = "You host now, the first host's save holds",
    [net_news_other_host] = "The host changed, the first one's save holds",
};

// a room's host is gone or changed: a toast says so to its player
void net_news_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NetNews);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(NetNews, news);
        spawn_toast(world, zox_get_link(world, e, CanvasLink), net_news_texts[news->value]);
    }
}

void zox_events_hudsnet(ecs* world) {
    zox_observer(net_news_event, EcsOnSet, [in] networking.NetNews);
}
