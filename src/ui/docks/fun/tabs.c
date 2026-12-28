// Tabs over the view: a strip along the top of the room the docks leave (DockTabs), the game's tab first, then one a
//  tab's content (DockTab), a child of the canvas filling the rest of that room while its tab is picked
//  - a tab's button links its content (DockTabLink, the game's none) and goes with it: delete the content to close it
//  - none open: no strip, the game's view is all of the room (docks_layout_event places it all)
//  - over a game's hud and floating windows (dock_tab_layer): the game's tab shows them
//  - a window can be one, docked in the middle: floating windows stay over it, and it waits off the canvas as a stack's do
//    (DockBehind), not hidden
#define dock_behind_shift (1 << 14)     // pixels up
#define dock_tabs_height 26
#define dock_tabs_font 12
#define dock_tab_close 18       // the room its x takes
#define dock_tab_gap 4
#define dock_tab_padding 5      // each side of its name
#define dock_tab_layer 200      // under the menubar (menubar_layer)

static int dock_tab_width(int characters, byte closes) {
    return characters * dock_tabs_font + 2 * dock_tab_padding + closes * dock_tab_close;
}

entity dock_tabs_strip(ecs* world, entity canvas) {
    return zox_get_child_by_id(world, canvas, zox_id(DockTabs));
}

// the canvas's open tab showing target (its content's Target), 0 if there's none
entity dock_tab_find(ecs* world, entity canvas, entity target) {
    entity_array_d* contents = zox_children_collect(world, canvas, zox_id(DockTab));
    entity found = 0;
    for (size_t i = 0; i < contents->size && !found; i++) {
        const entity content = contents->data[i];
        found = zox_has(content, Target) && zox_getv(content, Target) == target ? content : 0;
    }
    dispose_entity_array_d(contents);
    return found;
}

// content's button in the canvas's strip, the game's for 0
entity dock_tab_button(ecs* world, entity canvas, entity content) {
    const entity strip = dock_tabs_strip(world, canvas);
    if (!strip) {
        return 0;
    }
    entity_array_d* buttons = zox_children_collect(world, strip, zox_id(DockTabButton));
    entity found = 0;
    for (size_t i = 0; i < buttons->size && !found; i++) {
        found = zox_get_link(world, buttons->data[i], DockTabLink) == content ? buttons->data[i] : 0;
    }
    dispose_entity_array_d(buttons);
    return found;
}

static byte dock_is_window(ecs* world, entity content) {
    return zox_valid(zox_get_link(world, content, DockDragLink));
}

// shows content over the view (0 the game) and hides the others; one shown again gets the core Dirty: its owner hides
//  what it keeps hidden
static void dock_tab_show(ecs* world, entity canvas, entity content) {
    entity_array_d* contents = zox_children_collect(world, canvas, zox_id(DockTab));
    for (size_t i = 0; i < contents->size; i++) {
        const entity e = contents->data[i];
        const byte hidden = e != content;
        if (dock_is_window(world, e)) {
            zox_set_tag(e, DockBehind, hidden);
        } else if (hidden != zox_has(e, Invisible)) {
            set_children_render_disabled(world, e, hidden);
            if (!hidden) {
                zox_add(e, Dirty);
            }
        }
    }
    dispose_entity_array_d(contents);
}

// content shown and its tab the picked one, as the canvas is laid out: asking for its layout there never ended (tst window_tabs)
static void dock_tab_pick(ecs* world, entity canvas, entity content) {
    const entity button = dock_tab_button(world, canvas, content);
    if (button) {
        dock_tab_show(world, canvas, content);
        zox_setv(button, ActiveState, 1);
        zox_add(button, ActiveStateDirty);
    }
}

void dock_tab_select(ecs* world, entity canvas, entity content) {
    dock_tab_pick(world, canvas, content);
    zox_add(canvas, Dirty);     // last: its windows are placed by which is behind
}
