// tst: ui_scale_kept, the UI Scale changed: the mouse and the tooltip, made once with the canvas, are at it too, as a menu opened after is
//  - they stayed at their window's first size: tiny once it grew
//  - run: bash bsh/tst.sh ui_scale_kept
static byte zox_tst_ui_scale_kept_ready(ecs* world) {
    const entity canvas = zox_valid(dbg_player) ? zox_get_link(world, dbg_player, CanvasLink) : 0;
    const entity mouse = zox_valid(local_mouse) ? zox_get_link(world, local_mouse, TextureLink) : 0;
    zox_tst_waiting = "the player's canvas, its tooltip and mouse";
    return zox_valid(canvas) && zox_valid(mouse) && zox_get_child_by_id(world, canvas, zox_id(Tooltip));
}

static void zox_tst_ui_scale_kept_check(ecs* world) {
    const entity tooltip = zox_get_child_by_id(world, zox_get_link(world, dbg_player, CanvasLink), zox_id(Tooltip));
    const entity mouse = zox_get_link(world, local_mouse, TextureLink), held = get_player_data_mouse(world, dbg_player);
    const float before = ui_scale;
    const float scales[] = { before / 2, before };
    for (byte i = 0; i < 2; i++) {
        const byte font = zox_getv(tooltip, TextFontSize);
        const int across = zox_getv(mouse, LayoutSize).x, item = zox_getv(held, LayoutSize).x;
        const float by = i ? 2 : 0.5f;
        set_setting_float(world, get_settings(world), "UI Scale", scales[i]);
        const byte font_now = zox_getv(tooltip, TextFontSize);
        const int across_now = zox_getv(mouse, LayoutSize).x, item_now = zox_getv(held, LayoutSize).x;
        zox_tst_check(abs(font_now - (int) (font * by)) <= 1, "the tooltip's letters went from [%i] to [%i]", font, font_now);
        zox_tst_check(abs(across_now - (int) (across * by)) <= 1, "the mouse went from [%i] across to [%i]", across, across_now);
        zox_tst_check(abs(item_now - (int) (item * by)) <= 1, "what it holds went from [%i] across to [%i]", item, item_now);
        zox_tst_check(zox_getv(mouse, TextureSize).x == across_now, "its texture is [%i] across", zox_getv(mouse, TextureSize).x);
    }
}
