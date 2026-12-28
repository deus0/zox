static void dock_tab_click(ecs* world, ClickEventData event) {
    const entity content = zox_get_link(world, event.clicked, DockTabLink);
    if (content && zox_has(content, DockStacked)) {
        dock_stack_select(world, content);
    } else {
        dock_tab_select(world, zox_get_parent_by_id(world, event.clicked, zox_id(Canvas)), content);
    }
}

static void dock_tab_close_click(ecs* world, ClickEventData event) {
    const entity content = zox_get_link(world, zox_get_parent(world, event.clicked), DockTabLink);
    if (zox_valid(content)) {
        zox_delete(content);
    }
}

// a strip across the top of parent, on layer
static entity spawn_dock_tabs(ecs* world, entity parent, float2 anchor, byte layer) {
    const entity role = zox_id(WorkspaceSurface);
    const int2 size = { 1, dock_tabs_height };
    const entity strip = spawn_uic(world, prefab_element_frame, parent, anchor, int2_zero, size, size,
        style_fill(world, role), style_outline(world, role));
    zox_set_unique_name(strip, "dock_tabs");
    zox_setv(strip, FrameCorner, 0);
    zox_setv(strip, Layer, layer);
    zox_add(strip, DockTabs);
    zox_add(strip, ActiveSingle);
    zox_add_ordered_children(strip);
    return strip;
}

// a tab's button; the game's has no content and no x
static entity spawn_dock_tab_button(ecs* world, entity strip, const char* title, entity content, byte picked, byte layer) {
    const entity role = zox_id(PanelCaption);
    const int2 size = { dock_tab_width(strlen(title), content != 0), dock_tabs_height - 4 };
    const entity2 button = spawn_styled_panel_button(world, strip, title, int2_zero, size, zox_alignment_left,
        dock_tabs_font, role);
    zox_setv(button.x, Anchor, dock_left);
    zox_setv(button.x, Layer, layer + 1);
    zox_setv(button.y, Layer, layer + 2);
    zox_setv(button.y, TextPadding, ((byte2) { dock_tab_padding, 0 }));
    zox_add(button.x, DockTabButton);
    zox_setv(button.x, ClickEvent, &dock_tab_click);
    zox_setv(button.x, ActiveColor, style_font(world, role));
    zox_setv(button.x, ActiveState, picked);
    if (picked) {
        zox_add(button.x, ActiveStateDirty);
    }
    if (!content) {
        return button.x;
    }
    zox_link(world, button.x, DockTabLink, content);
    const int side = dock_tab_close - 4;
    const entity2 close = spawn_styled_panel_button(world, button.x, "x", (int2) { -dock_tab_close / 2 - 1, 0 },
        int2_single(side), zox_alignment_centre, dock_tabs_font, role);
    zox_setv(close.x, Anchor, dock_right);
    zox_setv(close.x, Layer, layer + 3);
    zox_setv(close.y, Layer, layer + 4);
    zox_setv(close.y, TextFitWidth, 2 * side);  // its padding is wider than it
    zox_setv(close.x, ClickEvent, &dock_tab_close_click);
    return button.x;
}

// a window's tab, dragged off it's out of there (dock_tab_drag)
static void spawn_dock_window_tab(ecs* world, entity strip, entity window, byte picked, byte layer) {
    const entity title = zox_get_child_by_id(world, zox_get_link(world, window, DockDragLink), zox_id(TextData));
    const TextData* text = title ? zox_get(title, TextData) : NULL;
    char* name = text ? convert_zext_to_text(text->value, text->length) : NULL;
    const entity button = spawn_dock_tab_button(world, strip, name ? name : "", window, picked, layer);
    free(name);
    zox_setv(button, DraggableState, 0);
    zox_setv(button, DraggingDelta, int2_zero);
    zox_add(button, Dragable);
}

static void dock_tab_add(ecs* world, entity canvas, entity content, const char* title, byte picked) {
    entity strip = dock_tabs_strip(world, canvas);
    if (!strip) {
        strip = spawn_dock_tabs(world, canvas, float2_half, dock_tab_layer);
        spawn_dock_tab_button(world, strip, "Game", 0, 0, dock_tab_layer);
    }
    zox_add(content, DockTab);
    zox_setv(content, Anchor, float2_half);
    if (dock_is_window(world, content)) {
        zox_add(content, Docked);
        spawn_dock_window_tab(world, strip, content, picked, dock_tab_layer);
        return;
    }
    zox_add(content, Selectable);
    zox_setv(content, SelectState, 0);
    zox_setv(content, Layer, dock_tab_layer);
    spawn_dock_tab_button(world, strip, title, content, picked, dock_tab_layer);
}

// content (a child of the canvas, selectable: no click goes through it) opened as a tab and picked; a window's named by its
//  header, title unread
void dock_tab_open(ecs* world, entity canvas, entity content, const char* title) {
    dock_tab_add(world, canvas, content, title, 1);
    dock_tab_show(world, canvas, content);
    zox_add(canvas, Dirty);     // last, as dock_tab_select has it
}
