// a whole number slider's points, a mark each along the foot of its track; when they'd be closer than slider_point_gap
//  only every second, third.. that has one at both ends (none between, if the range has no such step)
static void spawn_slider_points(ecs* world, entity slider, int height, float2 bounds, int4 track) {
    const int range = (int) (bounds.y - bounds.x), width = track.y - track.x;
    if (range <= 0 || width <= 0) {
        return;
    }
    int step = 1;
    while (step < range && (range % step || width * step < slider_point_gap * ui_scale * range)) {
        step++;
    }
    const int thick = int_max(1, slider_point_width * ui_scale);
    const int2 size = { width + thick, int_max(1, height / slider_point_height) };
    const entity e = spawn_ui(world, prefab_element, slider, float2_bottom, (int2) { 0, size.y * 3 / 2 }, size, size);
    zox_name("slider_points");
    TextureData pixels = { 0 };
    initialize_TextureData(&pixels, size.x * size.y);
    memset(pixels.value, 0, pixels.length * sizeof(color));
    const color tint = style_outline(world, zox_id(ElementHandle));
    for (int value = 0; value <= range; value += step) {
        const int left = slide_place(bounds, track, bounds.x + value) - track.x;
        for (int p = 0; p < thick * size.y; p++) {
            pixels.value[left + p % thick + p / thick * size.x] = tint;
        }
    }
    zox_set_ptr(e, TextureData, pixels);
    dispose_TextureData(&pixels);
    zox_add(e, TextureDirty);
}

// a slider, its name on it, and its handle at value within bounds; whole: its values are whole numbers, it snaps to them
//  (fun/slide.c) and shows them; returns the slider and its handle
entity2 spawn_slider(ecs* world, entity prefab, entity prefab_handle, entity parent, const char* name, int2 position,
    int2 size, float2 anchor, float value, float2 bounds, byte whole, byte handle_width, color fill, color outline, byte font_size,
    color font_fill, color font_outline)
{
    zox_instance(ui_prefab_for(world, prefab, parent));     // its 3D twin under a 3D parent
    zox_name("slider");
    zox_set(e, SliderLabel, { name });
    zox_set_parent_non_fragment(world, e, parent);
    ui_layer3_set(world, e, parent);
    zox_set(e, LayoutPosition, { position });
    zox_set(e, LayoutSize, { size });
    zox_set(e, Anchor, { anchor });
    zox_set(e, FillColor, { fill });
    zox_set(e, OutlineColor, { outline });
    zox_set(e, ElementFillColor, { fill });
    zox_set(e, ElementOutlineColor, { outline });
    // spawn handle
    const int side = size.x / 2 - handle_width / 2;
    const int4 track = { -side, side, 0, 0 };
    const int2 handle_position = { slide_place(bounds, track, value), 0 };
    if (whole) {
        spawn_slider_points(world, e, size.y, bounds, track);
    }
    const int2 handle_size = { handle_width, size.y };
    const entity handle = spawn_handle(
        world,
        prefab_handle,
        e,
        size,
        handle_position,
        handle_size,
        float2_half,
        style_fill(world, zox_id(ElementHandle)),
        style_outline(world, zox_id(ElementHandle)),
        0);
    zox_set(handle, SlideBounds, { bounds });
    if (whole) {
        zox_setv(handle, SlideWhole, 0);
    }
    zox_set_parent_non_fragment(world, handle, e);
    spawn_text(world, prefab_text, e, int2_zero, float2_centre, font_size, zox_alignment_centre, byte2_zero, name,
        font_fill, font_outline);
    return (entity2) { e, handle };
}
