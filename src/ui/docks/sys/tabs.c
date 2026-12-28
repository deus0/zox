static void dock_layout(ecs* world, entity element, int2 position, int2 size) {
    if (!int2_equals(zox_getv(element, LayoutPosition), position) ||
        !int2_equals(zox_getv(element, LayoutSize), size)) {
        zox_setv(element, LayoutPosition, position);
        zox_setv(element, LayoutSize, size);
        zox_add(element, Dirty);
    }
}

// a docked window's header doesn't drag it
static void dock_hold(ecs* world, entity element) {
    const entity drag = zox_get_link(world, element, DockDragLink);
    if (zox_valid(drag) && zox_has(drag, Dragable)) {
        zox_remove(drag, Dragable);
    }
}

static int dock_tab_characters(ecs* world, entity button) {
    return zox_get(zox_get_child_by_id(world, button, zox_id(TextData)), TextData)->length;
}

// the strip's tabs from its left in the order they opened, their names all smaller alike when they don't fit
//  - a stack's lose their x's first, the names need the room: its window's header has one
static void dock_tab_buttons_layout(ecs* world, entity strip, int width) {
    entity_array_d* buttons = zox_children_collect(world, strip, zox_id(DockTabButton));
    int characters = 0, room = width - dock_tab_gap;    // for the names
    for (size_t i = 0; i < buttons->size; i++) {
        characters += dock_tab_characters(world, buttons->data[i]);
        room -= dock_tab_width(0, zox_get_link(world, buttons->data[i], DockTabLink) != 0) + dock_tab_gap;
    }
    const byte names = room < characters * dock_tabs_font && !zox_has(zox_get_parent(world, strip), Canvas);
    room += names * dock_tab_close * (int) buttons->size;
    room = int_max(0, int_min(room, characters * dock_tabs_font));
    int left = dock_tab_gap;
    for (size_t i = 0; i < buttons->size; i++) {
        const entity button = buttons->data[i];
        const entity text = zox_get_child_by_id(world, button, zox_id(TextData));
        const entity close = zox_get_child_by_id(world, button, zox_id(Button));
        if (close && names != zox_has(close, Invisible)) {
            set_children_render_disabled(world, close, names);
        }
        const byte closes = close && !names;
        const int size = dock_tab_width(0, closes) + dock_tab_characters(world, button) * room / int_max(1, characters);
        dock_layout(world, button, (int2) { left + size / 2, 0 }, (int2) { size, dock_tabs_height - 4 });
        zox_add(button, LayoutSizeDirty);
        zox_setv(text, TextFitWidth, size - closes * dock_tab_close);
        left += size + dock_tab_gap;
    }
    dispose_entity_array_d(buttons);
}

// the strip along the top of the docks' room (middle: its middle, from the canvas's), the contents under it; returns the
//  strip's height, 0 with none open
static int dock_tabs_layout(ecs* world, entity canvas, int2 middle, int2 room) {
    const entity strip = dock_tabs_strip(world, canvas);
    if (!strip) {
        return 0;
    }
    const int height = int_min(dock_tabs_height, room.y);
    entity_array_d* contents = zox_children_collect(world, canvas, zox_id(DockTab));
    const entity last = contents->size ? contents->data[contents->size - 1] : 0;
    const byte closed = last && !zox_valid(zox_get_link(world, strip, ActiveLink));     // the picked one: the last shows
    for (size_t i = 0; i < contents->size; i++) {
        const entity e = contents->data[i];
        const byte behind = closed ? dock_is_window(world, e) && e != last : zox_has(e, DockBehind);
        dock_layout(world, e, (int2) { middle.x, middle.y - height / 2 + behind * dock_behind_shift }, (int2) { room.x, room.y - height });
        zox_add(e, LayoutSizeDirty);
        dock_hold(world, e);
    }
    dispose_entity_array_d(contents);
    if (!last) {
        zox_delete(strip);
        return 0;
    }
    if (closed) {
        dock_tab_select(world, canvas, last);
    }
    dock_layout(world, strip, (int2) { middle.x, middle.y + room.y / 2 - height / 2 }, (int2) { room.x, height });
    zox_add(strip, LayoutSizeDirty);
    dock_tab_buttons_layout(world, strip, room.x);
    return height;
}
