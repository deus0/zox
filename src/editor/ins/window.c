// a window's editor looks: its colors, its icon, dragged by its header, docked where its anchor is
static void editor_window_dress(ecs* world, entity canvas, entity window, entity header, entity body, byte icon) {
    ensure_editor_menubar(world, canvas);
    zox_setv(body, FillColor, editor_window_fill);
    zox_setv(body, OutlineColor, editor_window_outline);
    zox_setv(header, FillColor, editor_header_fill);
    zox_setv(header, OutlineColor, editor_header_outline);
    zox_setv(header, ElementFillColor, editor_header_fill);
    zox_setv(header, ElementOutlineColor, editor_header_outline);
    zox_add(window, Docked);
    window_dockable(world, window, header);
    window_header_icon(world, canvas, header, editor_icons[icon]);
    zox_add(window, EditorThemeDirty);
}

entity4 spawn_editor_window(
    ecs* world,
    entity prefab,
    entity canvas,
    const char* header_label,
    float2 anchor,
    int2 size,
    int font_size,
    byte icon)
{
    const int header_font_size = editor_header_font;
    const byte scrollbar_width = 6;
    entity4 e4 = spawn_window_list_at(
        world,
        prefab,
        canvas,
        int2_zero,
        size,
        zox_alignment_left,
        anchor,
        header_label,
        header_font_size,
        font_size,
        byte2_single(2),
        scrollbar_width,
        1,
        (ClickEvent) { button_event_close_window });
    // tighter rows than a game menu's: more fit in the editor's windows
    const entity list = e4.w;
    zox_setv(list, TextPadding, ((byte2) { 4 * ui_scale, 2 * ui_scale }));
    zox_setv(list, ListMargins, ((byte2) { 4 * ui_scale, 2 * ui_scale }));
    zox_setv(list, ListPadding, ((byte2) { 0, 2 * ui_scale }));
    spawn_window_search_button(world, e4.x, e4.y);
    editor_window_dress(world, canvas, e4.x, e4.y, e4.z, icon);
    zox_add(list, Dirty);   // last: a docked window fits its insides once its parts are there (window_list_layout_event)
    return e4;
}
