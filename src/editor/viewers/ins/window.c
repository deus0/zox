// a viewer's window, no list in it: the window, its header and its body
static entity3 spawn_viewer_window(ecs* world, entity canvas, const char* title, float2 anchor, int2 size, byte icon) {
    const entity3 e3 = spawn_window(world, prefab_window_textured, prefab_body, title, canvas, int2_zero, size, anchor,
        editor_header_font, (byte2) { 10 * ui_scale, 4 * ui_scale }, button_event_close_window);
    editor_window_dress(world, canvas, e3.x, e3.y, e3.z, icon);
    return e3;
}

// a button in a viewer's header
static entity spawn_viewer_button(ecs* world, entity header, const char* label, color fill, ClickEvent on_click) {
    const entity e = spawn_button(world, prefab_clickable, header, label, int2_zero, int2_single(20), (float2) { 1, 0.5f },
        zox_alignment_centre, 12, byte2_single(0), fill, editor_button_outline, editor_color_font, editor_color_fonto).x;
    zox_add(e, HeaderButton);
    zox_setv(e, ClickEvent, on_click.value);
    return e;
}

// what a camera of its own sees, filling a viewer's body: the picture and the camera, turned by its Euler
static entity2 spawn_viewer_picture(ecs* world, entity body, int2 size, float3 position, float3 euler) {
    const entity2 view = spawn_render_view(world, body, float2_half, int2_zero, size, position, quaternion_from_euler(euler), 1);
    zox_setv(view.x, AnchorSize, float2_one);
    zox_add(view.x, ViewerPicture);
    zox_add(view.x, Selectable);
    zox_setv(view.x, SelectState, 0);
    zox_setv(view.y, Euler, euler);
    zox_add(view.y, EulerOverride);
    zox_setv(view.y, Color, editor_header_fill);
    zox_setv(view.y, CameraNoise, 0);
    return view;
}
