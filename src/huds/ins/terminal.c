static inline byte player_terminal_open(ecs* world, entity player) {
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const entity panel = canvas ? zox_get_child_by_id(world, canvas, zox_id(MenuTerminal)) : 0;
    return panel && (!zox_has(panel, Invisible) || zox_has(panel, TerminalJustClosed));
}

enum {
    terminal_margin = 12,
    terminal_handle_height = 6,
    terminal_log_top = 8,
    terminal_log_bottom = 36,
    terminal_font_size = 12,
    terminal_log_padding = 4,
    terminal_choice_height = 40
};

// a game's own (Terminal) is the screen, its text read on a phone or a handheld: 30 letters over the tighter side
static inline float terminal_canvas_scale(int2 canvas_size) {
    return float_max(1, int_min(canvas_size.x, canvas_size.y) / 360.0f);
}

static inline float terminal_scale(ecs* world, entity panel) {
    return zox_has(panel, Terminal) ? terminal_canvas_scale(zox_getv(zox_get_parent(world, panel), LayoutSize)) : 1;
}

static inline int2 terminal_size(int2 canvas_size, byte is_game) {
    const int max_height = int_max(80, canvas_size.y - 2 * terminal_margin - terminal_handle_height);
    return (int2) { int_max(64, canvas_size.x - 2 * terminal_margin), is_game ? max_height : int_min(144, max_height) };
}

static inline int2 terminal_log_size(int2 size, float scale, int choices) {
    return (int2) { size.x - 12 * scale, int_max(0, size.y - (terminal_log_top + terminal_log_bottom + choices * terminal_choice_height) * scale) };
}

static inline entity terminal_history_label(ecs* world, entity panel) {
    const entity log = zox_get_child_by_id(world, panel, zox_id(TerminalLog));
    return log ? zox_get_child_by_id(world, log, zox_id(Text)) : 0;
}

static void terminal_capture_input(ecs* world, entity panel, entity player) {
    set_input_map(world, player, zox_id(MapTerminal), 1);
    const entity mouse = zox_get_child_by_id(world, player, zox_id(Mouse));
    if (mouse && zox_has(mouse, MouseLock)) {
        zox_setv(panel, TerminalMouseLock, zox_getv(mouse, MouseLock));
        zox_setv(mouse, MouseLock, 0);
    }
}

static void terminal_restore_input(ecs* world, entity panel, entity player) {
    set_input_map(world, player, zox_id(MapTerminal), 0);
    const entity mouse = zox_get_child_by_id(world, player, zox_id(Mouse));
    if (mouse && zox_has(mouse, MouseLock)) {
        zox_setv(mouse, MouseLock, zox_getv(panel, TerminalMouseLock));
    }
}

// its panel: on 3D huds a window ahead of the player (spawn_window), its body the panel's fill, found on the canvas
//  as a 2D one is
static entity terminal_spawn_panel(ecs* world, entity canvas, int2 size, byte layer) {
    if (zox_huds3D) {
        const entity window = spawn_window(world, prefab_window, prefab_body, "", canvas, int2_zero, size,
            (float2) { 0.5f, 1 }, 0, byte2_zero, NULL).x;
        zox_add(window, MenuTerminal);
        return window;
    }
    const entity panel = spawn_uic(world, prefab_menu_terminal, canvas, (float2) { 0.5f, 1 },
        (int2) { 0, -size.y / 2 - terminal_margin }, size, size, style_fill(world, zox_id(Header)), style_outline(world, zox_id(Header)));
    link_element_style(world, panel, zox_id(Header));
    zox_setv(panel, Layer, layer);
    return panel;
}

// what's in one: the line typed in at the bottom, what was said over it
static void terminal_spawn_contents(ecs* world, entity panel, int2 size, float scale, byte layer) {
    const entity2 field = spawn_button(world, prefab_button, panel, "",
        (int2) { 0, 17 * scale }, (int2) { size.x - 12 * scale, 24 * scale }, (float2) { 0.5f, 0 },
        zox_alignment_left, terminal_font_size * scale, byte2_single(4 * scale),
        style_fill(world, zox_id(Button)), style_outline(world, zox_id(Button)), style_font(world, zox_id(Button)), style_font_outline(world, zox_id(Button)));
    zox_add(field.x, TextLabel);
    zox_add(field.x, TextInput);
    zox_add(field.x, Mask);
    zox_add(field.x, TextInputSubmit);
    zox_setv(field.x, ClickEvent, &on_click_input_field);
    zox_setv(field.x, Layer, layer + 1);
    zox_setv(field.y, Layer, layer + 2);
    zox_setv(field.y, Anchor, ((float2) { 0, 0.5f }));
    zox_setv(field.y, LayoutPosition, ((int2) { 4, 0 }));
    const int2 log_size = terminal_log_size(size, scale, 0);
    const entity log = spawn_layout2(world, ui_prefab_for(world, prefab_layout2, panel), panel,
        (int2) { 0, -terminal_log_top * scale - log_size.y / 2 }, log_size, (float2) { 0.5f, 1 }, layer + 1);
    ui_layer3_set(world, log, panel);   // its text 3D too
    zox_setv(log, Layer, layer + 1);
    zox_add(log, TerminalLog);
    zox_add(log, Mask);
    const entity output = spawn_text(world, prefab_text, log, int2_zero, (float2) { 0, 1 },
        terminal_font_size * scale, zox_alignment_top_left, byte2_single(terminal_log_padding * scale), "", style_font(world, zox_id(Header)), style_font_outline(world, zox_id(Header)));
    zox_setv(output, Layer, layer + 1);
}

// is_game: a game played in text, its own (Terminal, told and picking, src/terminals): the screen, and it stays
static entity terminal_spawn(ecs* world, entity canvas, byte is_game) {
    if (!zox_valid(canvas) || !zox_has(canvas, Canvas)) {
        return 0;
    }
    const int2 canvas_size = zox_getv(canvas, LayoutSize);
    const int2 size = terminal_size(canvas_size, is_game);
    const byte layer = get_game_overlay_layer();
    const entity panel = terminal_spawn_panel(world, canvas, size, layer);
    if (zox_valid(main_app)) {
        zox_link(world, panel, ArgManagerLink, main_app);
    }
    zox_set(panel, TerminalHistory, { 0 });
    zox_setv(panel, TerminalScroll, 0);
    zox_setv(panel, TerminalMouseLock, 0);
    terminal_spawn_contents(world, panel, size, is_game ? terminal_canvas_scale(canvas_size) : 1, layer);
    if (is_game) {
        zox_setv(panel, Busy, 0);
        zox_add(panel, Window);     // a gamepad selects in it
        zox_add(panel, Terminal);
        return panel;
    }

    if (zox_huds3D) {
        return panel;   // dragged bigger only in 2D
    }
    const color grip = { 86, 94, 105, 255 };
    const entity handle = spawn_handle(world, prefab_handle, panel, size, (int2) { 0, -terminal_handle_height / 2 },
        (int2) { size.x, terminal_handle_height }, (float2) { 0.5f, 0 }, grip, grip, 1);
    zox_add(handle, DragResizes);
    zox_link(world, handle, DraggedLink, panel);
    zox_setv(handle, Layer, layer + 2);
    return panel;
}

entity spawn_menu_terminal(ecs* world, entity canvas) {
    return terminal_spawn(world, canvas, 0);
}

// a player's own game in text, on its canvas: the keyboard goes to it
entity spawn_game_terminal(ecs* world, entity canvas, entity player) {
    const entity panel = terminal_spawn(world, canvas, 1);
    if (panel) {
        zox_link(world, panel, PlayerLink, player);
        terminal_capture_input(world, panel, player);
    }
    return panel;
}

// its last lines that fit its log, height tall, offset of them back
static void terminal_show_rows(ecs* world, entity panel, int offset, int height) {
    const char* history = zox_get(panel, TerminalHistory)->value;
    int lines = history[0] ? 1 : 0;
    for (const char* c = history; *c; c++) {
        lines += *c == '\n';
    }
    const float scale = terminal_scale(world, panel);
    const int visible = int_max(1, (height - 2 * (int) (terminal_log_padding * scale) + default_line_padding) /
        ((int) (terminal_font_size * scale) + default_line_padding));
    offset = int_max(0, int_min(offset, lines - visible));
    zox_setv(panel, TerminalScroll, offset);
    int skip = int_max(0, lines - visible - offset);
    const char* start = history;
    while (skip--) {
        start = strchr(start, '\n') + 1;
    }
    const char* end = start;
    for (int row = 0; row < visible && *end; row++) {
        const char* newline = strchr(end, '\n');
        if (!newline) {
            end += strlen(end);
            break;
        }
        end = row + 1 == visible ? newline : newline + 1;
    }
    char view[sizeof(((TerminalHistory*) 0)->value)];
    snprintf(view, sizeof(view), "%.*s", (int) (end - start), start);
    const entity output = terminal_history_label(world, panel);
    if (output) {
        set_entity_text(world, output, view);
    }
}

static void terminal_show_history(ecs* world, entity panel, int offset) {
    const entity log = zox_get_child_by_id(world, panel, zox_id(TerminalLog));
    terminal_show_rows(world, panel, offset, log ? zox_getv(log, LayoutSize).y : 0);
}

// its log fits a size of it, over its choices
static void terminal_fit_log(ecs* world, entity panel, entity log, int2 size) {
    const float scale = terminal_scale(world, panel);
    const int2 log_size = terminal_log_size(size, scale, terminal_choices(world, panel));
    zox_setv(log, LayoutSize, log_size);
    zox_setv(log, LayoutPosition, ((int2) { 0, -terminal_log_top * scale - log_size.y / 2 }));
    zox_add(log, LayoutSizeDirty);
    terminal_show_rows(world, panel, zox_getv(panel, TerminalScroll), log_size.y);
}

static void terminal_resize_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity panel = it->entities[i];
        const entity canvas = zox_get_parent(world, panel);
        const entity log = zox_get_child_by_id(world, panel, zox_id(TerminalLog));
        if (!canvas || !log) {
            continue;
        }
        int2 size = zox_getv(panel, LayoutSize);
        const int max_height = int_max(80, zox_getv(canvas, LayoutSize).y - 2 * terminal_margin - terminal_handle_height);
        size.y = int_min(size.y, max_height);
        zox_setv(panel, LayoutSize, size);
        zox_setv(panel, LayoutPosition, ((int2) { 0, -size.y / 2 - terminal_margin }));
        zox_add(panel, LayoutSizeDirty);
        terminal_fit_log(world, panel, log, size);
    }
}

static void terminal_output(ecs* world, entity panel, const char* said) {
    char text[sizeof(((TerminalHistory*) 0)->value)];
    snprintf(text, sizeof(text), "%s", said);
    const entity output = zox_has(panel, Terminal) ? terminal_history_label(world, panel) : 0;
    if (output) {
        text_wrap(text, text_columns_in(world, output, zox_getv(zox_get_parent(world, output), LayoutSize)));
    }
    TerminalHistory* history = zox_getm(panel, TerminalHistory);
    const size_t length = strlen(text);
    if (length >= sizeof(history->value)) {
        return;
    }
    size_t used = strlen(history->value);
    while (used + length + 2 > sizeof(history->value)) {
        const char* next = strchr(history->value, '\n');
        if (!next) {
            history->value[0] = 0;
            used = 0;
            break;
        }
        const size_t drop = next + 1 - history->value;
        memmove(history->value, next + 1, used - drop + 1);
        used -= drop;
    }
    snprintf(history->value + used, sizeof(history->value) - used, "%s%s", used ? "\n" : "", text);
    int lines = 1;
    for (const char* c = text; *c; c++) {
        lines += *c == '\n';
    }
    const int offset = zox_getv(panel, TerminalScroll);
    terminal_show_history(world, panel, offset ? offset + lines : 0);
}

static void terminal_arg_result_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity request = it->entities[i];
        // only the terminal's own requests: another caller reads its reply, then deletes it (settings tst)
        const entity panel = zox_get_link(world, request, ArgReplyLink);
        if (panel && zox_has(panel, MenuTerminal)) {
            terminal_output(world, panel, zox_get(request, ArgResult)->value);
            zox_delete(request);
        }
    }
}

static void terminal_submit_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity field = it->entities[i];
        const entity panel = zox_get_parent(world, field);
        zox_remove(field, TextInputSubmitted);
        if (!zox_valid(panel) || !zox_has(panel, MenuTerminal)) {
            continue;
        }
        char* line = input_field_value(world, field);
        if (line[0]) {
            if (line[0] == '/' || terminal_choices(world, panel)) {
                terminal_output(world, panel, line);
            }
            terminal_line(world, panel, line);
            input_field_set_value(world, field, "");
        }
        free(line);
    }
}

static void on_click_terminal_choice(ecs* world, ClickEventData event) {
    const entity choice = zox_get_link(world, event.clicked, ValueLink);
    if (choice) {
        const entity panel = zox_get_parent(world, choice);
        terminal_output(world, panel, zox_getv(choice, ZoxName));
        terminal_pick(world, panel, choice);
    }
}

// a choice to press, a row of them from the top down over the line typed in
static void spawn_terminal_choice(ecs* world, entity panel, entity choice, int rows_under, byte layer) {
    const float scale = terminal_scale(world, panel);
    char text[80];
    snprintf(text, sizeof(text), "%i. %s", zox_getv(choice, IntValue), zox_getv(choice, ZoxName));
    const int height = terminal_choice_height * scale;
    const entity2 e2 = spawn_button(world, prefab_button, panel, text,
        (int2) { 0, terminal_log_bottom * scale + rows_under * height + height / 2 },
        (int2) { zox_getv(panel, LayoutSize).x - 12 * scale, height - 4 * scale }, (float2) { 0.5f, 0 },
        zox_alignment_centre, terminal_font_size * scale, byte2_single(4 * scale),
        style_fill(world, zox_id(Button)), style_outline(world, zox_id(Button)), style_font(world, zox_id(Button)), style_font_outline(world, zox_id(Button)));
    zox_setv(e2.x, Layer, layer + 1);
    zox_setv(e2.y, Layer, layer + 2);
    zox_setv(e2.x, ClickEvent, &on_click_terminal_choice);
    zox_link(world, e2.x, ValueLink, choice);
    if (zox_getv(choice, IntValue) == 1) {
        zox_add(e2.x, NavigationStart);
        zox_add(panel, NavigationPending);
    }
}

static void terminal_show_choices(ecs* world, entity panel) {
    const int count = terminal_choices(world, panel);
    zox_each_child(world, panel, zox_id(Choice), choice) {
        spawn_terminal_choice(world, panel, choice, count - zox_getv(choice, IntValue), zox_getv(panel, Layer));
    }
    terminal_fit_log(world, panel, zox_get_child_by_id(world, panel, zox_id(TerminalLog)), zox_getv(panel, LayoutSize));
}

static void terminal_choices_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity panel = zox_get_parent(world, it->entities[i]);
        if (zox_has(panel, MenuTerminal)) {
            terminal_show_choices(world, panel);
        }
    }
}

// a game's, its old size's contents gone
static void terminal_refit(ecs* world, entity panel) {
    const int2 size = zox_getv(panel, LayoutSize);
    terminal_spawn_contents(world, panel, size, terminal_scale(world, panel), zox_getv(panel, Layer));
    const entity output = terminal_history_label(world, panel);
    if (output) {
        text_wrap(zox_getm(panel, TerminalHistory)->value, text_columns_in(world, output, zox_getv(zox_get_parent(world, output), LayoutSize)));
    }
    terminal_show_choices(world, panel);
}

// a game's fills its canvas again (a phone turned, a window's size changed)
static void terminal_canvas_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_each_child(world, it->entities[i], zox_id(Terminal), panel) {
            const int2 size = terminal_size(zox_getv(it->entities[i], LayoutSize), 1);
            if (int2_equals(size, zox_getv(panel, LayoutSize))) {
                continue;
            }
            zox_setv(panel, LayoutSize, size);
            zox_setv(panel, LayoutPosition, ((int2) { 0, -size.y / 2 - terminal_margin }));
            zox_add(panel, LayoutSizeDirty);
            zox_each_child(world, panel, zox_id(LayoutSize), content) {
                zox_delete(content);
            }
            delay_event(world, &terminal_refit, panel, 0);
        }
    }
}

// a choice gone, its button with it
static void terminal_choice_gone_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_each_linked(world, ValueLink, it->entities[i], button) {
            zox_delete(button);
        }
    }
}
