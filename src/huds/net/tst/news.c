// tst: network_news, a player is told by a toast when their room's host is another (NetNews), each time
//  - run: bash bsh/tst.sh network_news
static void zox_tst_network_news_check(ecs* world) {
    const entity canvas = zox_new(), player = zox_new();
    zox_setv(canvas, PixelSize, ((int2) { 640, 360 }));
    zox_set_link(world, player, CanvasLink, canvas);
    const byte news[] = { net_news_hosts, net_news_other_host, net_news_other_host, net_news_kept };
    for (byte i = 0; i < sizeof(news); i++) {
        zox_setv(player, NetNews, news[i]);
        const entity toast = zox_get_child_by_id(world, canvas, zox_id(Toast));
        zox_tst_check(zox_valid(toast), "not told of [%i]", news[i]);
        if (zox_valid(toast)) {
            zox_delete(toast);
        }
    }
    zox_delete(player);
    zox_delete(canvas);
}
