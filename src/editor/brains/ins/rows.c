// a panel beside the neurons: rows of a caption and a number, that's a field if it can be given another
typedef struct {
    ecs* world;
    entity list;
    entity target;      // whose numbers they are
    int2 at;            // the next row's middle
    int top;
} brain_rows;

static entity brain_text(ecs* world, entity list, const char* text, int2 at, int width, byte font, byte alignment, entity role) {
    const entity e = spawn_text(world, prefab_text, list, at, float2_half, font, alignment, byte2_single(2), text,
        style_font(world, role), color_clear);
    link_element_style(world, e, role);
    nodegraph_view_layer(world, list, e, 5);
    zox_add(e, TextFit);
    zox_setv(e, TextFitFontSize, font);
    zox_setv(e, TextFitWidth, width);
    return e;
}

static void brain_shows(ecs* world, entity text, entity target, brain_field field) {
    zox_setv(text, Target, target);
    zox_setv(text, BrainField, field);
}

static brain_rows brain_rows_begin(ecs* world, entity list, const char* title, entity target, int2 at) {
    spawn_nodegraph_role_button(world, list, title, at, (int2) { brain_panel_width - 4, nodegraph_view_panel.y }, nodegraph_view_font,
        zox_alignment_left, zox_id(PanelHeader), target);
    return (brain_rows) { world, list, target, { at.x, at.y - brain_row_step - 4 }, at.y + nodegraph_view_panel.y / 2 + 2 };
}

static void brain_rows_end(brain_rows* rows) {
    const int bottom = rows->at.y + brain_row_step / 2 - 4;
    const entity card = spawn_styled_panel(rows->world, rows->list, (int2) { rows->at.x, (rows->top + bottom) / 2 },
        (int2) { brain_panel_width, rows->top - bottom }, zox_id(PanelSurface), 6);
    nodegraph_view_layer(rows->world, rows->list, card, 2);
}

static void brain_row_caption(brain_rows* rows, const char* caption) {
    brain_text(rows->world, rows->list, caption, (int2) { rows->at.x - brain_panel_width / 2 + 10, rows->at.y }, brain_panel_width - 20,
        brain_font, zox_alignment_left, zox_id(PanelCaption));
    rows->at.y -= brain_row_step;
}

static void brain_row_value(brain_rows* rows, int x, int width, brain_field field, byte editable) {
    ecs* world = rows->world;
    char text[32];
    const int2 at = { rows->at.x + x, rows->at.y + brain_row_step };
    brain_field_text(world, rows->target, field, text, sizeof(text));
    if (editable) {
        const entity2 e = nodegraph_spawn_value_field(world, rows->list, rows->target, 0, text, at, (int2) { width, brain_row_step - 4 }, brain_font);
        brain_shows(world, e.x, rows->target, field);
        brain_shows(world, e.y, rows->target, field);
    } else {
        brain_shows(world, brain_text(world, rows->list, text, (int2) { at.x + width / 2, at.y }, width, brain_font, zox_alignment_right,
            zox_id(PanelInset)), rows->target, field);
    }
}

static void brain_row(brain_rows* rows, brain_field_kind kind, entity source, byte editable) {
    brain_row_caption(rows, brain_field_names[kind]);
    brain_row_value(rows, brain_panel_width / 2 - 60, 100, (brain_field) { .kind = kind, .source = source }, editable);
}

// two or three buttons side by side
static void brain_row_buttons(brain_rows* rows, const char* const* labels, const byte* asks, int count) {
    ecs* world = rows->world;
    const int width = (brain_panel_width - 16) / count;
    for (int i = 0; i < count; i++) {
        const int2 at = { rows->at.x - (brain_panel_width - 16) / 2 + width / 2 + i * width, rows->at.y };
        const entity button = spawn_nodegraph_role_button(world, rows->list, labels[i], at, (int2) { width - 4, brain_row_step - 2 },
            brain_font, zox_alignment_centre, zox_id(PanelCaption), rows->target);
        zox_setv(button, BrainAsks, asks[i]);
        zox_setv(button, ClickEvent, &button_event_brain_asks);
    }
    rows->at.y -= brain_row_step;
}
