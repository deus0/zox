static void nodegraph_view_layer(ecs* world, entity list, entity element, byte above) {
    zox_setv(element, Layer, zox_getv(list, Layer) + above);
    zox_setv(element, BonusLayer, above - 1);
}

static entity spawn_nodegraph_role_button(ecs* world, entity list, const char* label, int2 at, int2 size,
    byte font, byte alignment, entity role, entity target)
{
    const lint key = nodegraph_key(nodegraph_kind_button, target, 0, alignment + (font << 8));
    entity e = nodegraph_keep(world, key);
    if (e) {
        nodegraph_keep_place(world, e, at, size);
        nodegraph_keep_label(world, e, label);
        nodegraph_keep_role(world, e, role);
    } else {
        const entity2 button = spawn_styled_panel_button(world, list, label, at, size, alignment, font, role);
        e = button.x;
        nodegraph_keyed(world, e, key);
        nodegraph_view_layer(world, list, e, 4);
        zox_setv(button.y, Layer, zox_getv(list, Layer) + 5);
    }
    zox_setv(e, Target, target);
    zox_setv(e, ClickEvent, &button_event_nodegraph_node);
    return e;
}

// a button in the view, layer over the list's (4: over its lines)
static entity spawn_nodegraph_view_button(ecs* world, entity list, const char* text, int2 position, int2 size,
    byte font, color outline, entity target, byte above)
{
    const lint key = nodegraph_key(nodegraph_kind_tag, target, 0, above + (font << 8));
    const entity kept = nodegraph_keep(world, key);
    if (kept) {
        nodegraph_keep_place(world, kept, position, size);
        nodegraph_keep_label(world, kept, text);
        nodegraph_keep_colors(world, kept, editor_button_fill, outline);
        return kept;
    }
    const byte layer = zox_getv(list, Layer) + above;
    const byte2 padding = { 4, 2 };
    const entity2 e2 = spawn_button(world, prefab_button, list, text, position, size, float2_half,
        zox_alignment_centre, font, padding, editor_button_fill, outline, editor_color_font, editor_color_fonto);
    nodegraph_keyed(world, e2.x, key);
    zox_setv(e2.x, FrameCorner, editor_button_corner);
    nodegraph_view_layer(world, list, e2.x, above);
    zox_setv(e2.y, Layer, layer + 1);
    zox_setv(e2.x, Target, target);
    zox_setv(e2.x, ClickEvent, ((ClickEvent) { &button_event_nodegraph_node }).value);
    // its text fits it, and zooms with it (TextFit)
    zox_add(e2.y, TextFit);
    zox_setv(e2.y, TextFitFontSize, font);
    zox_setv(e2.y, TextFitWidth, size.x);
    return e2.x;
}

// property: the component of target's it's the value of, 0 if it's target's own
static entity2 nodegraph_spawn_value_field(ecs* world, entity list, entity target, entity property, const char* value,
    int2 position, int2 size, byte font)
{
    const lint key = nodegraph_key(nodegraph_kind_field, target, property, font);
    const entity kept = nodegraph_keep(world, key);
    if (kept) {
        nodegraph_keep_place(world, kept, position, size);
        nodegraph_keep_label(world, kept, value);
        return (entity2) { kept, zox_get_child_by_id(world, kept, zox_id(TextFit)) };
    }
    const byte layer = zox_getv(list, Layer) + 5;
    const entity2 field = spawn_styled_panel_field(world, list, value, position, size, font);
    nodegraph_keyed(world, field.x, key);
    zox_add(field.x, NodegraphValueField);
    zox_setv(field.x, Target, target);
    nodegraph_view_layer(world, list, field.x, 5);
    zox_setv(field.y, Layer, layer + 1);
    return field;
}

// of: what it's on. interactive: it's clicked. way: which of a node's two
static entity nodegraph_spawn_socket(ecs* world, entity list, int2 at, color tint, entity of, byte interactive, byte way) {
    const lint key = nodegraph_key(nodegraph_kind_socket, of, 0, interactive + (way << 1));
    const entity kept = nodegraph_keep(world, key);
    if (kept) {
        nodegraph_keep_place(world, kept, at, int2_zero);
        nodegraph_keep_colors(world, kept, tint, tint);
        return kept;
    }
    const entity socket = spawn_panel_socket(world, list, at, tint, interactive);
    nodegraph_keyed(world, socket, key);
    nodegraph_view_layer(world, list, socket, 5);
    return socket;
}

static void nodegraph_view_socket(ecs* world, entity list, int2 at, color tint, entity of) {
    nodegraph_spawn_socket(world, list, at, tint, of, 0, 0);
}

// pointed at, a pin or a variable says its type and what's on it (value.c)
static void nodegraph_tooltip(ecs* world, entity e) {
    zox_add(e, Tooltipper);
    zox_setv(e, TooltipEvent, &nodegraph_pin_tooltip);
}

static entity nodegraph_action_socket(ecs* world, entity list, int2 at, color tint, entity target, byte way, ClickEvent action) {
    const entity socket = nodegraph_spawn_socket(world, list, at, tint, target, 1, way);
    zox_set_link(world, socket, NodegraphSocketLink, target);
    zox_setv(socket, ClickEvent, action.value);
    nodegraph_tooltip(world, socket);
    return socket;
}

// dragged on the view (eve/nodegraph_drag.c). stays: it's where a wire's from and stays there, else it's moved itself
static void nodegraph_draggable(ecs* world, entity e, byte stays) {
    zox_setv(e, DraggableState, 0);
    zox_setv(e, DraggingDelta, int2_zero);
    zox_setv(e, PanMoved, 0);
    zox_add(e, NodegraphDrag);
    zox_add(e, Dragable);
    if (stays) {
        zox_add(e, DragStays);
    }
}

// a pin's button on a panel's edge (an input left, an output right): clicked, it wires (button_event_nodegraph_pin)
static void spawn_nodegraph_pin_button(ecs* world, entity list, const char* label, int2 at, int2 size, entity pin,
    byte chosen)
{
    const entity e = spawn_nodegraph_role_button(world, list, label, at, size, nodegraph_pin_font,
        zox_has(pin, NodeOutput) ? zox_alignment_right : zox_alignment_left,
        chosen ? zox_id(PanelHeader) : zox_id(PanelCaption), pin);
    zox_setv(e, ClickEvent, &button_event_nodegraph_pin);
    nodegraph_draggable(world, e, 1);
    nodegraph_tooltip(world, e);
    if (zox_has(pin, NodeInput)) {
        zox_add(e, ClickOnPress);
    }
}

static void nodegraph_exec_socket(ecs* world, entity list, int2 at, entity node, byte output, byte selected) {
    const color tint = selected ? nodegraph_chosen_color : nodegraph_socket_color;
    if (output && nodegraph_terminal(world, node)) {
        nodegraph_view_socket(world, list, at, tint, node);
        return;
    }
    const entity socket = nodegraph_action_socket(world, list, at, tint, node, output,
        (ClickEvent) { button_event_nodegraph_execution });
    if (output) {
        zox_add(socket, NodegraphExecOutput);
        nodegraph_draggable(world, socket, 1);
    }
}

static void nodegraph_spawn_pin_value(ecs* world, entity list, entity canvas, entity target, const char* text,
    int2 at, int2 size, byte font)
{
    byte count;
    const char* const* options = nodegraph_value_options(world, target, &count);
    if (options && zox_has(target, ByteValue)) {
        const lint key = nodegraph_key(nodegraph_kind_options, target, 0, zox_getv(target, ByteValue));
        const entity kept = nodegraph_keep(world, key);
        if (kept) {
            nodegraph_keep_place(world, kept, at, size);
            return;
        }
        const byte layer = zox_getv(list, Layer) + 5;
        const entity control = spawn_dropdown_action(world, list, canvas, at, size, float2_half, options, count,
            zox_getv(target, ByteValue), font, layer, (ClickEvent) { button_event_nodegraph_enum });
        nodegraph_keyed(world, control, key);
        zox_setv(control, Target, target);
        nodegraph_view_layer(world, list, control, 5);
    } else {
        nodegraph_spawn_value_field(world, list, target, 0, text, at, size, font);
    }
}

// where a node's next property row goes
typedef struct {
    ecs* world;
    entity list;
    entity node;
    int2 at;
    int width;
    int caption;
} NodegraphPropertyDraw;

static void nodegraph_draw_caption(const NodegraphPropertyDraw* draw, entity component, const char* label, int2 at) {
    ecs* world = draw->world;
    const lint key = nodegraph_key(nodegraph_kind_caption, draw->node, component, draw->caption);
    const entity kept = nodegraph_keep(world, key);
    if (kept) {
        nodegraph_keep_place(world, kept, at, int2_zero);
        return;
    }
    const entity text = spawn_text(world, prefab_text, draw->list, at, float2_half, nodegraph_pin_font,
        zox_alignment_left, byte2_single(2), label, style_font(world, zox_id(PanelCaption)), color_clear);
    nodegraph_keyed(world, text, key);
    link_element_style(world, text, zox_id(PanelCaption));
    nodegraph_view_layer(world, draw->list, text, 4);
    zox_add(text, TextFit);
    zox_setv(text, TextFitFontSize, nodegraph_pin_font);
    zox_setv(text, TextFitWidth, draw->caption);
}

static entity nodegraph_draw_toggle(const NodegraphPropertyDraw* draw, entity component, byte active, int2 at, int2 size) {
    ecs* world = draw->world;
    const lint key = nodegraph_key(nodegraph_kind_toggle, draw->node, component, active);
    const entity kept = nodegraph_keep(world, key);
    if (kept) {
        nodegraph_keep_place(world, kept, at, size);
        return kept;
    }
    const entity e = spawn_toggle(world, prefab_button, draw->list, active ? "On" : "Off", at, size, float2_half,
        nodegraph_pin_font, (byte2) { 4, 2 }, style_fill(world, zox_id(PanelInset)),
        style_outline(world, zox_id(PanelInset)), style_font(world, zox_id(PanelInset)),
        style_font_outline(world, zox_id(PanelInset)), active);
    nodegraph_keyed(world, e, key);
    zox_setv(e, FrameCorner, 2);
    link_element_style(world, e, zox_id(PanelInset));
    zox_setv(e, Target, draw->node);
    zox_setv(e, ClickEvent, &button_event_nodegraph_property_toggle);
    nodegraph_view_layer(world, draw->list, e, 5);
    return e;
}

static void nodegraph_draw_property(entity component, const char* label, const char* value, byte toggle, void* context) {
    NodegraphPropertyDraw* draw = context;
    ecs* world = draw->world;
    const int left = draw->at.x - draw->width / 2;
    nodegraph_draw_caption(draw, component, label, (int2) { left, draw->at.y });
    const int2 size = { draw->width - draw->caption - 4, nodegraph_view_pin.y };
    const int2 at = { left + draw->caption + 4 + size.x / 2, draw->at.y };
    const entity field = toggle ? nodegraph_draw_toggle(draw, component, value[0] == '1', at, size) :
        nodegraph_spawn_value_field(world, draw->list, draw->node, component, value, at, size, nodegraph_pin_font).x;
    zox_set_link(world, field, NodegraphPropertyLink, component);
    draw->at.y -= nodegraph_pin_step;
}
