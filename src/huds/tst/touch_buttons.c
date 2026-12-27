// tst: touch_buttons, a game's own touch buttons are spawned where it puts them (com/touch.c, ins/touch.c)
//  - two in the bottom right corner, one over the other, the first's icon drawn by a graph; and pause, every game's
//  - run: bash bsh/tst.sh touch_buttons
static void zox_tst_touch_buttons_first(ecs* world, ClickEventData event) { (void) world; (void) event; }
static void zox_tst_touch_buttons_second(ecs* world, ClickEventData event) { (void) world; (void) event; }

static byte zox_tst_touch_buttons_ready(ecs* world) {
    return zox_valid(zox_tst_ui_fixture_canvas(world));
}

static void zox_tst_touch_buttons_check(ecs* world) {
    const entity canvas = zox_tst_ui_fixture_canvas(world);
    const entity adds[] = {
        add_touch_button(world, (TouchButton) { .click = { &zox_tst_touch_buttons_first }, .corner = float2_bottom_right, .graph = texture_graph_arrow }),
        add_touch_button(world, (TouchButton) { .click = { &zox_tst_touch_buttons_second }, .corner = float2_bottom_right, .place = 1 }) };
    const entity menu = spawn_menu_game_touch(world, prefab_menu_play_touch, dbg_player, canvas);
    const entity first = zox_tst_find_click(world, menu, &zox_tst_touch_buttons_first);
    const entity second = zox_tst_find_click(world, menu, &zox_tst_touch_buttons_second);
    zox_tst_check(zox_valid(zox_tst_find_click(world, menu, &button_event_pause_game)), "no pause button");
    zox_tst_check(zox_valid(first) && zox_valid(second), "the game's buttons: [%i] [%i]", zox_valid(first), zox_valid(second));
    if (zox_valid(first) && zox_valid(second)) {
        const int2 at = zox_getv(first, LayoutPosition), over = zox_getv(second, LayoutPosition);
        const int size = zox_getv(first, LayoutSize).y;
        zox_tst_check(at.x < 0 && at.y >= size / 2, "the corner's button is off the screen at [%ix%i]", at.x, at.y);
        zox_tst_check(over.x == at.x && over.y >= at.y + size, "the second at [%ix%i] isn't over the first at [%ix%i]", over.x, over.y,
            at.x, at.y);
        int drawn = 0;
        zox_each_child(world, first, zox_id(NodeGraphLinker), icon) {
            drawn += zox_get_link(world, icon, NodeGraphLink) == texture_graph_arrow;
        }
        zox_tst_check(drawn == 1, "[%i] icons by the graph", drawn);
    }
    zox_delete(menu);
    zox_delete(adds[0]);
    zox_delete(adds[1]);
}
