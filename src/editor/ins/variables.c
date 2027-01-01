// A graph's variables in a panel over the corner of its window (ins/nodegraph.c), there wherever the view is panned to
//  - its title opens and closes it, its search is over a list that scrolls (the wheel, its bar): the graph's variables, or while
//    its + is open the types there are to add. Each word typed is in a name, a type or a value; Enter picks the first
//  - a variable's row: an arrow that unfolds it (Unfolded, the window's), its type's colour, its name and value. Clicked: inspected,
//    lit up on each pin it's on, to wire to the next input clicked. Unfolded: its name, delete and value under it
//  - dragged onto an input a row wires it, onto the view it's placed there, to wire from (eve/nodegraph_drag.c)
//  - its parts are the scrollview's beside the view's list, which pans and zooms what's in it. Each is at its place from the
//    top left, tagged NodegraphVariables, and NodegraphVariablesRow those that change with the search
#define nodegraph_variables_row ((int2) { nodegraph_variables_width - 16, 24 })
#define nodegraph_variables_step 27
#define nodegraph_variables_find 52     // the width of its search's caption
#define nodegraph_variables_layer 9     // over the view's list
#define nodegraph_variables_bar 10      // the width of its list's scrollbar, about: a scrollview's is in ui_scale's
#define nodegraph_variables_indent 34   // a row's arrow and dot, left of its name

// what it's drawn with
typedef struct {
    entity window, view, graph, chosen;
    char search[input_field_max_length + 1];
    // the field being typed in, kept as it's drawn again: a variable's name or its value
    entity typed;
    byte typed_name;
    char text[input_field_max_length + 1];
    int scroll;
} NodegraphVariablesDraw;

// its list that scrolls, 0 if it's closed
entity nodegraph_variables_list(ecs* world, entity view) {
    const entity area = zox_get_child_by_id(world, view, zox_id(NodegraphVariablesList));
    return area ? zox_get_link(world, area, ListUILink) : 0;
}

// a part of it at its place from the view's top left
static void nodegraph_variables_part(ecs* world, entity view, entity e, int2 at, byte above, byte row) {
    zox_setv(e, Anchor, ((float2) { 0, 1 }));
    zox_setv(e, LayoutPosition, at);
    nodegraph_view_layer(world, view, e, above);
    zox_add(e, NodegraphVariables);
    if (row) {
        zox_add(e, NodegraphVariablesRow);
    }
}

// a button on it, its text over it
static entity spawn_nodegraph_variables_button(ecs* world, entity view, const char* label, int2 at, int2 size,
    byte alignment, entity role, entity target, ClickEvent click, byte row)
{
    // one that does nothing is its words
    lint key = nodegraph_key(nodegraph_kind_panel, target, (entity) (size_t) click.value, alignment);
    for (const char* c = click.value ? "" : label; *c; c++) {
        key = nodegraph_key_add(key, *c);
    }
    const entity kept = nodegraph_keep(world, key);
    if (kept) {
        nodegraph_keep_place(world, kept, at, size);
        nodegraph_keep_label(world, kept, label);
        nodegraph_keep_role(world, kept, role);
        return kept;
    }
    const entity2 button = spawn_styled_panel_button(world, view, label, at, size, alignment, nodegraph_pin_font, role);
    nodegraph_keyed(world, button.x, key);
    nodegraph_variables_part(world, view, button.x, at, nodegraph_variables_layer + 1, row);
    zox_setv(button.y, Layer, zox_getv(view, Layer) + nodegraph_variables_layer + 2);
    zox_setv(button.x, Target, target);
    zox_setv(button.x, ClickEvent, click.value);
    return button.x;
}

// what's in its list, over it. The list is made in the same frame, its own layer can't be read yet: from its view's
static inline byte nodegraph_variables_list_layer(ecs* world, entity view) {
    return zox_getv(view, Layer) + nodegraph_variables_layer + 3;
}

static void nodegraph_variables_in(ecs* world, entity view, entity e) {
    zox_setv(e, Layer, nodegraph_variables_list_layer(world, view));
    zox_setv(e, BonusLayer, 0);
}

// a button in its list, its text over it: at is from the list's middle
static entity nodegraph_variables_listed(ecs* world, entity view, entity2 button, entity target) {
    nodegraph_variables_in(world, view, button.x);
    zox_setv(button.y, Layer, nodegraph_variables_list_layer(world, view) + 1);
    zox_setv(button.x, Target, target);
    return button.x;
}

// kind: which of those of one target
static entity spawn_nodegraph_variables_item(ecs* world, entity view, entity list, const char* label, int2 at, int2 size,
    byte alignment, entity role, entity target, byte kind, ClickEvent click)
{
    const lint key = nodegraph_key(nodegraph_kind_row, target, (entity) (size_t) click.value, kind);
    entity e = nodegraph_keep(world, key);
    if (e) {
        nodegraph_keep_place(world, e, at, size);
        nodegraph_keep_label(world, e, label);
        nodegraph_keep_role(world, e, role);
        return e;
    }
    e = nodegraph_variables_listed(world, view,
        spawn_styled_panel_button(world, list, label, at, size, alignment, nodegraph_pin_font, role), target);
    nodegraph_keyed(world, e, key);
    zox_setv(e, ClickEvent, click.value);
    return e;
}

static void spawn_nodegraph_variables_dot(ecs* world, entity view, entity list, int2 at, color tint, entity variable, lint key) {
    entity e = nodegraph_keep(world, key);
    if (e) {
        nodegraph_keep_place(world, e, at, int2_zero);
        nodegraph_keep_colors(world, e, tint, tint);
        return;
    }
    e = spawn_panel_socket(world, list, at, tint, variable != 0);
    nodegraph_keyed(world, e, key);
    nodegraph_variables_in(world, view, e);
    if (variable) {
        zox_set_link(world, e, NodegraphSocketLink, variable);
        zox_setv(e, ClickEvent, &button_event_nodegraph_variable);
        nodegraph_tooltip(world, e);
    }
}

// a field of a variable's, what was typed in it still there
static entity spawn_nodegraph_variables_field(ecs* world, const NodegraphVariablesDraw* draw, entity list, const char* text,
    int2 at, int2 size, entity variable, byte name)
{
    const byte typed = draw->typed == variable && draw->typed_name == name;
    const lint key = nodegraph_key(nodegraph_kind_field, variable, 0, name);
    const entity kept = nodegraph_keep(world, key);
    if (kept) {
        nodegraph_keep_place(world, kept, at, size);
        nodegraph_keep_label(world, kept, text);
        return kept;
    }
    const entity e = nodegraph_variables_listed(world, draw->view,
        spawn_styled_panel_field(world, list, typed ? draw->text : text, at, size, nodegraph_pin_font), variable);
    nodegraph_keyed(world, e, key);
    zox_add(e, NodegraphValueField);
    if (name) {
        zox_add(e, NodegraphVariableName);
    }
    if (typed) {
        delay_event(world, &nodegraph_search_focus, e, 0);
    }
    return e;
}

static void button_event_nodegraph_variables_open(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    zox_set_tag(window, NodegraphVariablesHidden, !zox_has(window, NodegraphVariablesHidden));
    nodegraph_window_refresh(world, window);
}

static void button_event_nodegraph_variables_add(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    zox_set_tag(window, NodegraphVariablesAdding, !zox_has(window, NodegraphVariablesAdding));
    zox_remove(window, NodegraphVariablesHidden);
    nodegraph_window_refresh(world, window);
}

static void button_event_nodegraph_variables_clear(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity field = zox_get_child_by_id(world, zox_get_link(world, window, ScrollviewLink), zox_id(NodegraphSearch));
    if (field) {
        input_field_set_value(world, field, "");
        nodegraph_window_refresh(world, window);
    }
}

// its arrow clicked (ui/widgets/ins/fold_arrow.c): its window's Unfolded are others
static void nodegraph_variables_fold_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        nodegraph_window_refresh(world, it->entities[i]);
    }
}

// an unfolded one's name, delete beside it, and its value, from y down; returns the y under them
static int nodegraph_variables_unfolded(ecs* world, const NodegraphVariablesDraw* draw, entity list, entity variable, int2 row, int y) {
    const int2 size = { row.x - nodegraph_variables_indent, row.y };
    const int x = nodegraph_variables_indent / 2;
    char text[80];
    get_editor_entity_label(world, variable, text, sizeof(text));
    const int2 remove_size = { size.y, size.y }, name_size = { size.x - remove_size.x - 4, size.y };
    const entity remove = spawn_nodegraph_variables_item(world, draw->view, list, "x", (int2) { x + (size.x - remove_size.x) / 2, y },
        remove_size, zox_alignment_centre, zox_id(PanelExit), variable, nodegraph_menu_delete, (ClickEvent) { button_event_nodegraph_create });
    zox_setv(remove, NodegraphMenuKind, nodegraph_menu_delete);
    spawn_nodegraph_variables_field(world, draw, list, text, (int2) { x - (size.x - name_size.x) / 2, y }, name_size, variable, 1);
    y -= nodegraph_variables_step;
    nodegraph_variable_value(world, variable, text, sizeof(text));
    if (!text[0]) {
        return y;
    }
    byte count;
    const char* const* options = nodegraph_value_options(world, variable, &count);
    if (options && zox_has(variable, ByteValue)) {
        const int2 at = { x, y };
        const lint key = nodegraph_key(nodegraph_kind_options, variable, 0, zox_getv(variable, ByteValue));
        const entity kept = nodegraph_keep(world, key);
        if (kept) {
            nodegraph_keep_place(world, kept, at, size);
            return y - nodegraph_variables_step;
        }
        const entity canvas = zox_get_parent_by_id(world, draw->view, zox_id(Canvas));
        const entity control = spawn_dropdown_action(world, list, canvas, at, size, float2_half, options,
            count, zox_getv(variable, ByteValue), nodegraph_pin_font, nodegraph_variables_list_layer(world, draw->view),
            (ClickEvent) { button_event_nodegraph_enum });
        nodegraph_keyed(world, control, key);
        nodegraph_variables_in(world, draw->view, control);
        zox_setv(control, Target, variable);
    } else {
        spawn_nodegraph_variables_field(world, draw, list, text, (int2) { x, y }, size, variable, 0);
    }
    return y - nodegraph_variables_step;
}

static inline byte nodegraph_variables_bar_units() {
    return int_max(1, (int) roundf(nodegraph_variables_bar / ui_scale));
}

static inline int nodegraph_variables_bar_width() {
    return (byte) (nodegraph_variables_bar_units() * ui_scale);
}

// under the pointer where nothing on it is: the wheel there isn't the graph's
static void nodegraph_variables_solid(ecs* world, entity e) {
    zox_add(e, Selectable);
    zox_setv(e, SelectState, 0);
    zox_add(e, Clickable);
    zox_setv(e, ClickState, 0);
    zox_setv(e, Clicker, 0);
    zox_setv(e, ClickDisabled, 0);
    zox_set(e, ClickEvent, { NULL });
}

static void nodegraph_variables_style(ecs* world, entity e, entity role) {
    zox_setv(e, FillColor, style_fill(world, role));
    zox_setv(e, OutlineColor, style_outline(world, role));
    link_element_style(world, e, role);
}

// its bar over the card, its handle over that and under a menu: once they're there to be found
static void nodegraph_variables_bar_layers(ecs* world, entity area) {
    const entity handle = zox_valid(area) ? get_scrollview_handle(world, area) : 0;
    if (!handle) {
        return;
    }
    const entity bar = zox_get_parent(world, handle);
    zox_setv(bar, Layer, zox_getv(area, Layer) + 2);
    zox_setv(handle, Layer, zox_getv(area, Layer) + 3);
    zox_setv(handle, BonusLayer, 0);
    nodegraph_variables_style(world, bar, zox_id(PanelInset));
    nodegraph_variables_style(world, handle, zox_id(PanelHeader));
}

// the area its list scrolls in, high of it shown from top down; returns the list
static entity spawn_nodegraph_variables_list(ecs* world, const NodegraphVariablesDraw* draw, int top, int high, int whole) {
    const int2 size = { nodegraph_variables_row.x, high };
    const int2 at = { nodegraph_variables_margin + 8 + size.x / 2, top - high / 2 };
    const lint key = nodegraph_key(nodegraph_kind_area, 0, 0, 0);
    const entity kept = nodegraph_keep(world, key);
    if (kept) {
        const entity old = zox_get_link(world, kept, ListUILink);
        nodegraph_keep_from(world, old, 0);
        nodegraph_keep_place(world, kept, at, size);
        const int scroll = int_clamp(draw->scroll, 0, whole - high);
        if (zox_getv(old, ListScrollY) != scroll) {
            zox_setv(old, ListScrollY, scroll);
        }
        const int2 within = { size.x - (whole > high ? nodegraph_variables_bar_width() : 0), high };
        if (!int2_equals(zox_getv(old, LayoutSize), within)) {
            scrollview_fit_list_size(world, old, size, size.x - within.x, 0);
        }
        zox_add(old, ListPositionDirty);    // its bar, by what's in it now
        return old;
    }
    const entity area = spawn_scrollview(world, draw->view, at, size, float2_half, nodegraph_variables_bar_units(), 1, 1, whole > high, 0);
    nodegraph_keyed(world, area, key);
    nodegraph_variables_part(world, draw->view, area, at, nodegraph_variables_layer + 1, 1);
    zox_add(area, NodegraphVariablesList);
    delay_event(world, &nodegraph_variables_bar_layers, area, 0);
    const entity list = spawn_uic(world, prefab_list, area, float2_half, int2_zero, size, size, empty_color, empty_color);
    zox_setv(list, Layer, nodegraph_variables_list_layer(world, draw->view) - 1);
    zox_setv(list, BonusLayer, 0);
    zox_set_link(world, area, ListUILink, list);
    zox_set_link(world, list, ScrollviewLink, area);
    zox_add(list, ListFreeform);
    zox_setv(list, ListVisible, 255);
    zox_setv(list, ListAlignment, zox_alignment_centre);
    zox_setv(list, ListMargins, byte2_zero);
    zox_setv(list, ListScrollY, int_clamp(draw->scroll, 0, whole - high));
    scrollview_fit_list_size(world, list, size, whole > high ? nodegraph_variables_bar_width() : 0, 0);
    nodegraph_variables_solid(world, list);
    zox_add(list, ListPositionDirty);
    return list;
}

// the variables with search in them, in order
static entity_array_d* nodegraph_variables_found(ecs* world, entity graph, const char* search) {
    entity_array_d* variables = zox_children_collect(world, graph, zox_id(NodeVariable));
    entity_array_d* found = create_entity_array_d(variables->size + 1);
    char label[320];
    for (size_t i = 0; i < variables->size; i++) {
        nodegraph_variable_label(world, variables->data[i], label, sizeof(label) - 48);
        const size_t length = strlen(label);
        snprintf(label + length, sizeof(label) - length, " %s", nodegraph_variable_type_name(world, variables->data[i]));
        if (nodegraph_search_match(label, search)) {
            entity_array_d_add(found, variables->data[i]);
        }
    }
    dispose_entity_array_d(variables);
    return found;
}

// the types to add with search in them, from y down
static void nodegraph_variables_types(ecs* world, const NodegraphVariablesDraw* draw, entity list, int2 row, int y) {
    byte first = 1;
    for (uint i = 0; i < nodegraph_variable_types_count; i++) {
        const NodegraphVariableType type = nodegraph_variable_types[i];
        if (!nodegraph_search_match(type.name, draw->search)) {
            continue;
        }
        spawn_nodegraph_variables_dot(world, draw->view, list, (int2) { 8 - row.x / 2, y }, type.tint, 0,
            nodegraph_key(nodegraph_kind_dot, 0, 0, type.kind));
        const entity add = spawn_nodegraph_variables_item(world, draw->view, list, type.name, (int2) { 10, y }, (int2) { row.x - 20, row.y },
            zox_alignment_left, first ? zox_id(PanelHeader) : zox_id(PanelCaption), draw->graph, type.kind,
            (ClickEvent) { button_event_nodegraph_create });
        zox_setv(add, NodegraphMenuKind, type.kind);
        zox_set_tag(add, NodegraphSearchFirst, first);
        first = 0;
        y -= nodegraph_variables_step;
    }
}

static void spawn_nodegraph_variables_arrow(ecs* world, const NodegraphVariablesDraw* draw, entity canvas, entity list,
    entity variable, byte unfolded, int2 at)
{
    const lint key = nodegraph_key(nodegraph_kind_arrow, variable, 0, 0);
    const entity kept = nodegraph_keep(world, key);
    if (kept) {
        nodegraph_keep_place(world, kept, at, int2_zero);
        set_fold_arrow(world, kept, variable, unfolded, 0);
        return;
    }
    const entity arrow = spawn_fold_arrow(world, canvas, list, draw->window, variable, unfolded, 14,
        nodegraph_variables_list_layer(world, draw->view));
    nodegraph_keyed(world, arrow, key);
    zox_setv(arrow, Anchor, float2_half);
    zox_setv(arrow, LayoutPosition, at);
    nodegraph_variables_in(world, draw->view, arrow);
}

static void nodegraph_variables_listing(ecs* world, const NodegraphVariablesDraw* draw, entity list,
    const entity_array_d* found, int2 row, int y)
{
    const entity canvas = zox_get_parent_by_id(world, draw->view, zox_id(Canvas));
    char label[256];
    for (size_t i = 0; i < found->size; i++) {
        const entity variable = found->data[i];
        const byte unfolded = zox_is_linked(world, draw->window, Unfolded, variable);
        spawn_nodegraph_variables_arrow(world, draw, canvas, list, variable, unfolded, (int2) { 8 - row.x / 2, y });
        spawn_nodegraph_variables_dot(world, draw->view, list, (int2) { 24 - row.x / 2, y }, nodegraph_variable_tint(world, variable), variable,
            nodegraph_key(nodegraph_kind_dot, variable, 0, 0));
        nodegraph_variable_label(world, variable, label, sizeof(label));
        const entity e = spawn_nodegraph_variables_item(world, draw->view, list, label, (int2) { nodegraph_variables_indent / 2, y },
            (int2) { row.x - nodegraph_variables_indent, row.y }, zox_alignment_left,
            variable == draw->chosen ? zox_id(PanelHeader) : zox_id(PanelCaption), variable, 0,
            (ClickEvent) { button_event_nodegraph_variable });
        nodegraph_draggable(world, e, 1);   // its list clips it: a copy of it goes with the pointer
        zox_set_tag(e, NodegraphSearchFirst, !i);
        y -= nodegraph_variables_step;
        if (unfolded) {
            y = nodegraph_variables_unfolded(world, draw, list, variable, row, y);
        }
    }
}

// how high its list is with all of it shown, rows
static int nodegraph_variables_count(ecs* world, const NodegraphVariablesDraw* draw, byte adding, const entity_array_d* found) {
    int count = 0;
    for (uint i = 0; adding && i < nodegraph_variable_types_count; i++) {
        count += nodegraph_search_match(nodegraph_variable_types[i].name, draw->search);
    }
    char value[80];
    for (size_t i = 0; !adding && i < found->size; i++) {
        count++;
        if (zox_is_linked(world, draw->window, Unfolded, found->data[i])) {
            nodegraph_variable_value(world, found->data[i], value, sizeof(value));
            count += 1 + (value[0] != 0);
        }
    }
    return count;
}

// its list, as high as there's room for, and the card it's all on
static void nodegraph_variables_rows(ecs* world, const NodegraphVariablesDraw* draw) {
    const entity view = draw->view;
    const int2 row = nodegraph_variables_row;
    const int left = nodegraph_variables_margin + 8;
    const byte open = !zox_has(draw->window, NodegraphVariablesHidden);
    const byte adding = zox_has(draw->window, NodegraphVariablesAdding);
    int top = -nodegraph_variables_margin - 8 - nodegraph_variables_step;
    if (open) {
        if (draw->search[0]) {
            spawn_nodegraph_variables_button(world, view, "x", (int2) { left + row.x - row.y / 2, top - row.y / 2 },
                int2_single(row.y), zox_alignment_centre, zox_id(PanelCaption), 0,
                (ClickEvent) { button_event_nodegraph_variables_clear }, 1);
        }
        top -= nodegraph_variables_step;
        entity_array_d* found = nodegraph_variables_found(world, draw->graph, draw->search);
        const int count = nodegraph_variables_count(world, draw, adding, found);
        const int whole = int_max(1, count) * nodegraph_variables_step;
        const int room = zox_getv(view, LayoutSize).y + top - nodegraph_variables_margin - 8;
        const int high = int_min(whole, int_max(room, nodegraph_variables_step));
        if (count) {
            const entity list = spawn_nodegraph_variables_list(world, draw, top, high, whole);
            const int2 within = { row.x - (whole > high ? nodegraph_variables_bar_width() + 2 : 0), row.y };
            const int y = high / 2 - nodegraph_variables_step / 2;
            if (adding) {
                nodegraph_variables_types(world, draw, list, within, y);
            } else {
                nodegraph_variables_listing(world, draw, list, found, within, y);
            }
        } else {
            spawn_nodegraph_variables_button(world, view, draw->search[0] ? "nothing like it" : "none yet, + adds one",
                (int2) { left + row.x / 2, top - row.y / 2 }, row, zox_alignment_left, zox_id(PanelCaption), 0,
                (ClickEvent) { 0 }, 1);
        }
        dispose_entity_array_d(found);
        top -= high;
    }
    const int high = -nodegraph_variables_margin, low = top - 5;
    const int2 size = { nodegraph_variables_width, high - low }, at = { nodegraph_variables_margin + size.x / 2, (high + low) / 2 };
    const lint key = nodegraph_key(nodegraph_kind_card, 0, 0, 0);
    const entity kept = nodegraph_keep(world, key);
    if (kept) {
        nodegraph_keep_place(world, kept, at, size);
        return;
    }
    const entity card = spawn_styled_panel(world, view, at, size, zox_id(PanelSurface), 6);
    nodegraph_keyed(world, card, key);
    nodegraph_variables_part(world, view, card, at, nodegraph_variables_layer, 1);
    nodegraph_variables_solid(world, card);
}

// what's typed in its search and its fields, and how far it's scrolled, as it was drawn
//  - its search starts empty as its + opens or closes, ready to be typed in
static byte nodegraph_variables_kept(ecs* world, NodegraphVariablesDraw* draw, byte adding) {
    const entity list = nodegraph_variables_list(world, draw->view);
    const entity search = zox_get_child_by_id(world, draw->view, zox_id(NodegraphSearch));
    const entity field = input_field_focus;
    const byte same = search && zox_has(search, NodegraphVariablesAdding) == adding;
    if (same) {
        char* text = input_field_value(world, search);
        snprintf(draw->search, sizeof(draw->search), "%s", text);
        free(text);
        draw->scroll = list ? zox_getv(list, ListScrollY) : 0;
    }
    const entity named = zox_get_link(world, draw->window, NodegraphNamedLink);
    if (named) {
        draw->typed = named;
        draw->typed_name = 1;
        draw->scroll = INT_MAX / 2;     // the last of them
        zox_unlink(world, draw->window, NodegraphNamedLink, named);
    } else if (same && list && zox_valid(field) && zox_get_parent(world, field) == list) {
        char* text = input_field_value(world, field);
        snprintf(draw->text, sizeof(draw->text), "%s", text);
        free(text);
        draw->typed = zox_getv(field, Target);
        draw->typed_name = zox_has(field, NodegraphVariableName);
    }
    return same ? search == field : adding;
}

static void spawn_nodegraph_variables_search(ecs* world, const NodegraphVariablesDraw* draw, int2 at, int2 size, byte adding, byte focus) {
    const lint key = nodegraph_key(nodegraph_kind_search, 0, 0, adding);
    if (nodegraph_keep(world, key)) {
        return;     // what's typed is in it
    }
    const entity view = draw->view;
    const entity2 field = spawn_styled_panel_field(world, view, draw->search, at, size, nodegraph_pin_font);
    nodegraph_keyed(world, field.x, key);
    nodegraph_variables_part(world, view, field.x, at, nodegraph_variables_layer + 1, 0);
    zox_setv(field.y, Layer, zox_getv(view, Layer) + nodegraph_variables_layer + 2);
    zox_setv(field.x, Target, draw->graph);
    zox_add(field.x, NodegraphSearch);
    if (adding) {
        zox_add(field.x, NodegraphVariablesAdding);
    }
    if (focus) {
        delay_event(world, &nodegraph_search_focus, field.x, 0);
    }
}

// drawn with its graph, in its redraw (fill.c)
void fill_nodegraph_variables(ecs* world, entity window, entity graph, entity chosen) {
    const entity view = zox_get_link(world, window, ScrollviewLink);
    const byte open = !zox_has(window, NodegraphVariablesHidden), adding = open && zox_has(window, NodegraphVariablesAdding);
    NodegraphVariablesDraw draw = { .window = window, .view = view, .graph = graph, .chosen = chosen };
    const byte searching = nodegraph_variables_kept(world, &draw, adding);
    const int2 row = nodegraph_variables_row;
    const int left = nodegraph_variables_margin + 8;
    int y = -nodegraph_variables_margin - 8 - row.y / 2;
    const int title = row.x - row.y - 4;
    spawn_nodegraph_variables_button(world, view, open ? "v Variables" : "> Variables", (int2) { left + title / 2, y },
        (int2) { title, row.y }, zox_alignment_left, zox_id(PanelHeader), graph,
        (ClickEvent) { button_event_nodegraph_variables_open }, 0);
    spawn_nodegraph_variables_button(world, view, adding ? "-" : "+", (int2) { left + row.x - row.y / 2, y },
        int2_single(row.y), zox_alignment_centre, zox_id(PanelHeader), graph,
        (ClickEvent) { button_event_nodegraph_variables_add }, 0);
    if (open) {
        y -= nodegraph_variables_step;
        const int2 size = { row.x - nodegraph_variables_find - row.y - 4, row.y };
        const int2 at = { left + nodegraph_variables_find + size.x / 2, y };
        spawn_nodegraph_variables_button(world, view, adding ? "type" : "find", (int2) { left + nodegraph_variables_find / 2 - 2, y },
            (int2) { nodegraph_variables_find - 4, row.y }, zox_alignment_left, zox_id(PanelCaption), 0, (ClickEvent) { 0 }, 0);
        spawn_nodegraph_variables_search(world, &draw, at, size, adding, searching && !draw.typed);
    }
    nodegraph_variables_rows(world, &draw);
}

// its search typed in: only its list is drawn again, from its top, the field's still being typed in
void nodegraph_variables_search(ecs* world, entity window, const char* search) {
    const entity view = zox_get_link(world, window, ScrollviewLink);
    const entity source = zox_get_link(world, window, NodegraphSourceLink);
    NodegraphVariablesDraw draw = { .window = window, .view = view, .graph = zox_getv(window, Target) };
    draw.chosen = !source ? zox_get_link(world, window, NodegraphSelectedLink) :
        zox_has(source, VariableReference) ? zox_get_link(world, source, VariableLink) : source;
    snprintf(draw.search, sizeof(draw.search), "%s", search);
    nodegraph_keep_begin();
    nodegraph_keep_from(world, view, zox_id(NodegraphVariablesRow));
    nodegraph_variables_rows(world, &draw);
    nodegraph_keep_end(world);
}
