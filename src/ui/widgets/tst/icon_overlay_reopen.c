// tst: icon_overlay_reopen, an icon's overlay that is off stays off when its window is hidden and shown again
static void zox_tst_icon_overlay_reopen_check(ecs* world) {
    const entity window = zox_new(), overlay = zox_new();
    zox_set_parent(world, overlay, window);
    set_icon_overlay_visible(world, overlay, 0);
    set_children_render_disabled(world, window, 1);
    set_children_render_disabled(world, window, 0);
    zox_tst_check(zox_getv(overlay, Alpha) == 0, "an off overlay was seen after the window was hidden and shown again");
    set_icon_overlay_visible(world, overlay, 1);
    set_children_render_disabled(world, window, 1);
    set_children_render_disabled(world, window, 0);
    zox_tst_check(zox_getv(overlay, Alpha) == 1, "an on overlay was not seen after the window was hidden and shown again");
    zox_tst_check(!zox_has(overlay, Invisible), "an on overlay kept Invisible after the window was hidden and shown again");
    zox_delete(window);
}