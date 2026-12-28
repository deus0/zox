// tst: data_mouse_corner, the held item's icon of a player not on the mouse sits top right of its screen, one on the mouse follows it (sys/data_mouse.c)
//  - a canvas of 800x600 of a player on a gamepad, an icon with a device link: the link goes and it is its margin in from the corner
//  - the player on the keyboard and mouse, the first player, with a mouse there: the icon follows that mouse
//  - run: bash bsh/tst.sh data_mouse_corner
static byte zox_tst_data_mouse_corner_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_data_mouse_corner_check(ecs* world) {
    const entity player = zox_new(), canvas = zox_new(), icon = zox_new(), mouse = zox_new();
    zox_setv(player, DeviceMode, zox_device_mode_gamepad);
    zox_add(canvas, Canvas);
    zox_setv(canvas, LayoutSize, ((int2) { 800, 600 }));
    zox_link(world, canvas, PlayerLink, player);
    zox_add(icon, DataMouse);
    zox_setv(icon, Anchor, float2_zero);
    zox_setv(icon, LayoutSize, ((int2) { 64, 64 }));
    zox_setv(icon, LayoutPosition, int2_zero);
    zox_set_parent(world, icon, canvas);
    zox_link(world, icon, DeviceLink, mouse);
    const entity old_players = zox_players[0], old_mouse = local_mouse;
    zox_players[0] = player;
    local_mouse = mouse;
    zox_run(world, zox_id(data_mouse_corner_system));
    const int margin = (int) (8 * ui_scale);
    const int2 corner = { 800 - margin - 32, 600 - margin - 32 };
    zox_tst_check(!zox_valid(zox_get_link(world, icon, DeviceLink)), "a player on a gamepad still has its icon on the mouse");
    zox_tst_check(int2_equals(zox_getv(icon, LayoutPosition), corner), "the icon is at [%i %i], not top right at [%i %i]",
        zox_getv(icon, LayoutPosition).x, zox_getv(icon, LayoutPosition).y, corner.x, corner.y);
    zox_setv(player, DeviceMode, zox_device_mode_keyboardmouse);
    zox_run(world, zox_id(data_mouse_corner_system));
    zox_tst_check(zox_get_link(world, icon, DeviceLink) == mouse, "a player on the mouse does not have its icon follow it");
    zox_players[0] = old_players;
    local_mouse = old_mouse;
    zox_delete(canvas);
    zox_delete(player);
    zox_delete(mouse);
}
