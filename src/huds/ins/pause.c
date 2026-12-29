const char *menu_options_header_label = "Ponder";
const char *menu_paused_header_label = "Still";
const char* pause_label_confirm = "Wander";
const char* pause_label_options = "Settings";
const char* pause_label_exit = "Leave";

// the pause menu, on a canvas (the shared one over the whole window: one for every player, huds/fun/pause_canvas.c)
entity spawn_menu_paused(ecs *world, entity canvas) {
    byte window_alignment = zox_huds_window_alignment;
    float2 window_anchor = zox_huds_window_anchor;
    byte header_font_size = zox_huds_element_font_size * ui_scale;
    byte list_font_size = zox_huds_element_font_size * ui_scale;
    byte2 list_padding = byte2_single(zox_huds_list_padding * ui_scale);
    int elements_count = 0;
    SpawnListElement elements[3];
    elements[elements_count++] = (SpawnListElement) {
        .text = pause_label_confirm,
        .on_click = { &button_event_return_to_game },
    };
    elements[elements_count++] = (SpawnListElement) {
        .text = pause_label_options,
        .on_click = { &button_event_pause_options },
    };
    elements[elements_count++] = (SpawnListElement) {
        .text = pause_label_exit,
        .on_click = { &button_event_end_game },
    };
    entity e;
    e = spawn_window_list_on(
        world,
        prefab_window,
        canvas,
        menu_paused_header_label,
        header_font_size,
        list_font_size,
        (ClickEvent) {
            &button_event_return_to_game
        },
        1,
        0,
        0,
        window_alignment,
        window_anchor,
        list_padding,
        NULL,
        elements,
        elements_count,
        elements_count).x;
    zox_name("menu_paused");
    zox_add(e, MenuPaused);
    zox_add(e, PreInitialize);
    return e;
}

// the saving screen, over the pause menu's canvas: Cancel while it saves, and once it failed why (its error, in plain
//  words) with Back to the game and Leave without saving
entity spawn_menu_saving(ecs* world, entity canvas, const char* failed_error) {
    byte header_font_size = zox_huds_element_font_size * ui_scale;
    byte list_font_size = zox_huds_element_font_size * ui_scale;
    byte2 list_padding = byte2_single(zox_huds_list_padding * ui_scale);
    char header[160];
    snprintf(header, sizeof(header), failed_error ? "Not saved: %s" : "Saving", failed_error);
    SpawnListElement elements[2];
    int elements_count = 0;
    if (failed_error) {
        elements[elements_count++] = (SpawnListElement) { .text = "Back", .on_click = { &button_event_saving_cancel } };
        elements[elements_count++] = (SpawnListElement) { .text = "Leave without saving", .on_click = { &button_event_saving_leave } };
    } else {
        elements[elements_count++] = (SpawnListElement) { .text = "Cancel", .on_click = { &button_event_saving_cancel } };
    }
    const entity e = spawn_window_list_on(world, prefab_window, canvas, header, header_font_size, list_font_size,
        (ClickEvent) { &button_event_saving_cancel }, 1, 0, 0, zox_huds_window_alignment,
        zox_huds_window_anchor, list_padding, NULL, elements, elements_count, elements_count).x;
    zox_name("menu_saving");
    zox_add(e, MenuSaving);
    if (failed_error) {
        zox_add(e, GameSavingFailed);   // which of the two it is
    }
    zox_add(e, PreInitialize);
    return e;
}
