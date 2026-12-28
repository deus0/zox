// The texture viewer: an entity's pixels large and sharp, on a checkerboard where they're see through
//  - a copy of them as they are when it's opened; the wheel zooms, right drag pans (ui fun/pan.c)
#define texture_view_checks 32      // squares along its longer side

static byte texture_view_shows(ecs* world, entity e) {
    if (!zox_has(e, TextureData) || !zox_has(e, TextureSize)) {
        return 0;
    }
    const int2 size = zox_getv(e, TextureSize);
    return size.x > 0 && size.y > 0 && zox_get(e, TextureData)->length >= size.x * size.y;
}

static entity spawn_texture_view_layer(ecs* world, entity parent, int2 size, const TextureData* pixels) {
    const entity e = spawn_ui(world, prefab_element, parent, float2_half, int2_zero, int2_single(1), size);
    zox_setv(e, PanBase, int4_zero);
    zox_set_ptr(e, TextureData, *pixels);
    zox_add(e, TextureDirty);
    return e;
}

entity spawn_window_texture(ecs* world, entity canvas, entity source) {
    const int2 size = zox_getv(source, TextureSize);
    char name[64], title[96];
    get_editor_entity_label(world, source, name, sizeof(name));
    snprintf(title, sizeof(title), "%s %ix%i", name, size.x, size.y);
    const entity3 e3 = spawn_viewer_window(world, canvas, title, float2_half, int2_half(zox_getv(canvas, LayoutSize)), editor_icon_texture);
    zox_add(e3.x, TextureUI);
    const entity view = spawn_ui(world, prefab_element, e3.z, float2_half, int2_zero, int2_single(1), int2_single(1));
    zox_setv(view, AnchorSize, float2_one);
    make_list_pannable(world, view);
    zox_setv(view, ListZoom, texture_view_zoom);
    zox_add(view, Mask);
    zox_add(view, TextureView);
    const int longest = int_max(size.x, size.y);
    const int2 checks = { int_max(1, texture_view_checks * size.x / longest), int_max(1, texture_view_checks * size.y / longest) };
    TextureData checker = { 0 };
    initialize_TextureData(&checker, checks.x * checks.y);
    for (uint i = 0; i < checker.length; i++) {
        checker.value[i] = (i % checks.x + i / checks.x) % 2 ? editor_button_fill : editor_button_outline;
    }
    const entity back = spawn_texture_view_layer(world, view, checks, &checker);
    dispose_TextureData(&checker);
    spawn_texture_view_layer(world, back, size, zox_get(source, TextureData));
    return e3.x;
}
