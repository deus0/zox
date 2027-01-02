// a variable's or a pin's value as text ("" for none: a reference), as its field reads it back (nodegraph_variable_parse)
static void nodegraph_variable_value(ecs* world, entity variable, char* text, uint size) {
    NodegraphProperty value;
    text[0] = 0;
    if (nodegraph_value_property(world, variable, &value)) {
        nodegraph_format_property(value.type, zox_get_id(variable, value.component), text, size);
    }
}

// 0 if text isn't its value's type, 1 already that, 2 changed
byte nodegraph_variable_parse(ecs* world, entity variable, const char* text) {
    NodegraphProperty value;
    return nodegraph_value_property(world, variable, &value) ?
        nodegraph_set_property_value(world, variable, value, text, NULL) : 0;
}

// each word of search somewhere in text, whatever their case
static byte nodegraph_search_match(const char* text, const char* search) {
    char words[input_field_max_length + 1];
    snprintf(words, sizeof(words), "%s", search);
    for (char* c = words; *c; c++) {
        *c = tolower((unsigned char) *c);
    }
    for (char* word = words; *word;) {
        char* end = word + strcspn(word, " ");
        const byte last = !*end;
        *end = 0;
        if (!window_search_match(text, word)) {
            return 0;
        }
        word = last ? end : end + 1;
    }
    return 1;
}

// a variable's type as it's searched for and added, or what it refers to
static const char* nodegraph_variable_type_name(ecs* world, entity variable);

// a variable's row: its name and value
static void nodegraph_variable_label(ecs* world, entity variable, char* text, uint size) {
    char value[64];
    nodegraph_variable_value(world, variable, value, sizeof(value));
    const char* name = zox_has(variable, ZoxName) ? zox_getv(variable, ZoxName) : "?";
    const entity asset = zox_get_link(world, variable, ValueLink);
    if (zox_has(variable, ColorValue)) {
        const color is = zox_getv(variable, ColorValue);    // as numbers it's too long for a row
        snprintf(text, size, "%s: %02x%02x%02x", name, is.r, is.g, is.b);
    } else if (value[0]) {
        snprintf(text, size, "%s: %s", name, value);
    } else if (zox_valid(asset)) {
        if (zox_has(asset, ZoxName)) {
            get_editor_entity_label(world, asset, value, sizeof(value));
        } else {
            snprintf(value, sizeof(value), "%s", zox_has(asset, VoxelNode) ? "Voxels" :
                (zox_has(asset, Shape3) || zox_has(asset, Shape2)) ? "Shape" : "Reference");
        }
        snprintf(text, size, "%s: %s", name, value);
    } else {
        snprintf(text, size, "%s", name);
    }
}

typedef struct {
    const char* type;
    color tint;
    entity source;
    byte editable;
} NodegraphPinInfo;

// a pin as its node's kind has it (nodes' NodeLineInput), NULL for a kind with no lines
static const NodeLineInput* nodegraph_pin_line(ecs* world, entity pin) {
    const entity node = zox_has(pin, NodeInput) || zox_has(pin, NodeOutput) ? zox_get_parent(world, pin) : 0;
    const entity kind = zox_valid(node) ? node_kind(world, node) : 0;
    const NodeLine* line = kind ? zox_get(kind, NodeLine) : NULL;
    for (byte i = 0; line && i < line->count; i++) {
        // an input and an output can have one role (a sound's)
        if (zox_has_id(pin, *line->inputs[i].at) && !(line->inputs[i].flags & node_line_output) == !zox_has(pin, NodeOutput)) {
            return &line->inputs[i];
        }
    }
    return NULL;
}

// what a pin's wire carries, a tag of the variable on it (a build's GeometryValue): 0 if its kind doesn't say
static entity nodegraph_pin_carries(ecs* world, entity pin, entity source) {
    const NodeLineInput* line = nodegraph_pin_line(world, pin);
    if (line && line->flags & node_line_output && !line->carries) {     // what's on its "of", changed
        line = node_kind_pin(world, zox_get_parent(world, pin), zox_id(PinIn));
    }
    return !line || !line->carries ? 0 : line->other && source && zox_has_id(source, *line->other) ? *line->other : *line->carries;
}

// what's carried by its tag's name: a module's the editor can be without
static const struct { const char* tag; const char* type; color tint; } nodegraph_carried[] = {
    { "GeometryValue", "Geometry", { 120, 205, 150, 255 } }, { "MeshValue", "Mesh", { 110, 196, 220, 255 } },
    { "MaterialValue", "Material", { 232, 132, 120, 255 } }, { "TextureValue", "Texture", { 245, 192, 110, 255 } },
    { "TransformValue", "Place", { 174, 149, 248, 255 } }, { "PlacedValue", "Placed", { 200, 205, 120, 255 } },
};

static NodegraphPinInfo nodegraph_pin_info(ecs* world, entity pin) {
    const entity source = zox_get_link(world, pin, VariableLink);
    const entity value = source ? source : pin;
    const byte input = zox_has(pin, NodeInput);
    const entity asset = zox_get_link(world, value, ValueLink);
    const byte editable = input && !source && !asset;
    if (zox_has(value, ColorValue)) {
        return (NodegraphPinInfo) { "RGBA", { 235, 145, 200, 255 }, source, editable };
    }
    if (zox_has(value, Int3Value) || zox_has(value, Byte3Value) || zox_has(value, Float2Value) || zox_has(value, Float3Value)) {
        return (NodegraphPinInfo) { "Vec3", { 174, 149, 248, 255 }, source, editable };
    }
    if (zox_has(value, TextValue)) {
        return (NodegraphPinInfo) { "Name", { 232, 214, 150, 255 }, source, 0 };
    }
    if (zox_has(value, PinSound)) {
        return (NodegraphPinInfo) { "Sound", { 130, 205, 245, 255 }, source, 0 };
    }
    if (zox_has(value, FloatValue)) {
        return (NodegraphPinInfo) { "Float", { 109, 220, 175, 255 }, source, editable };
    }
    if (zox_has(value, ByteValue) || zox_has(value, IntValue)) {
        return (NodegraphPinInfo) { "Int", { 112, 188, 247, 255 }, source, editable };
    }
    const entity parent = zox_has(pin, NodeVariable) ? zox_get_parent(world, pin) : 0;
    if (zox_has(pin, PinTexture) || (asset && zox_has(asset, TextureData)) ||
        (parent && zox_has(parent, TextureGraph) && find_node_variable(world, parent, node_graph_target) == pin)) {
        return (NodegraphPinInfo) { "Texture", { 245, 192, 110, 255 }, source, 0 };
    }
    if (zox_has(pin, PinSource) || zox_has(pin, PinDetail) || (asset && zox_has(asset, VoxelNode))) {
        return (NodegraphPinInfo) { "Voxels", { 222, 146, 127, 255 }, source, 0 };
    }
    if (zox_has(pin, PinShape) || zox_has(pin, PinCutout) || zox_has(pin, PinWfcContain) || zox_has(pin, PinWfcFill) ||
        (asset && (zox_has(asset, Shape3) || zox_has(asset, Shape2)))) {
        return (NodegraphPinInfo) { "Shape", { 238, 171, 104, 255 }, source, 0 };
    }
    const entity carries = nodegraph_pin_carries(world, pin, source);
    for (uint i = 0; carries && i < sizeof(nodegraph_carried) / sizeof(*nodegraph_carried); i++) {
        if (!strcmp(zox_get_name(carries), nodegraph_carried[i].tag)) {
            return (NodegraphPinInfo) { nodegraph_carried[i].type, nodegraph_carried[i].tint, source, 0 };
        }
    }
    return (NodegraphPinInfo) { asset ? "Ref" : NULL, { 155, 162, 183, 255 }, source, 0 };
}

static const char* nodegraph_variable_type_name(ecs* world, entity variable) {
    const struct { entity value; const char* name; } types[] = {
        { zox_id(Byte3Value), "vector" }, { zox_id(ByteValue), "byte" }, { zox_id(IntValue), "integer" },
        { zox_id(FloatValue), "float" }, { zox_id(ColorValue), "color" }, { zox_id(Float3Value), "float vector" },
        { zox_id(Float2Value), "range" },
    };
    for (uint i = 0; i < sizeof(types) / sizeof(*types); i++) {
        if (zox_has_id(variable, types[i].value)) {
            return types[i].name;
        }
    }
    const char* type = nodegraph_pin_info(world, variable).type;
    return type ? type : "";
}

// the placed variable a pin is wired from, 0 if none or if the pin has been given something else since
static entity nodegraph_pin_reference(ecs* world, entity pin) {
    const entity reference = zox_get_link(world, pin, ReferenceLink);
    const entity variable = zox_valid(reference) ? zox_get_link(world, reference, VariableLink) : 0;
    return variable && variable == zox_get_link(world, pin, VariableLink) ? reference : 0;
}

// the graph variable a pin reads (an input) or writes (an output) with no wire to it: named on the pin, 0 if none
static entity nodegraph_pin_variable(ecs* world, entity pin, NodegraphPinInfo info) {
    return info.source && zox_has(info.source, NodeVariable) && !nodegraph_pin_reference(world, pin) ? info.source : 0;
}

// the pins that read or write a variable, disposed by the caller
static entity_array_d* nodegraph_variable_pins(ecs* world, entity variable) {
    return zox_linked_collect(world, VariableLink, variable);
}

// a variable's type and its colour; one that only references something is what it's wired to, or from
static NodegraphPinInfo nodegraph_variable_info(ecs* world, entity variable) {
    NodegraphPinInfo info = nodegraph_pin_info(world, variable);
    entity_array_d* wired = info.type ? NULL : nodegraph_variable_pins(world, variable);
    for (size_t i = 0; wired && !info.type && i < wired->size; i++) {
        if (zox_has(wired->data[i], NodeInput) || zox_has(wired->data[i], NodeOutput)) {
            info = nodegraph_pin_info(world, wired->data[i]);
        }
    }
    if (wired) {
        dispose_entity_array_d(wired);
    }
    return info;
}

static color nodegraph_variable_tint(ecs* world, entity variable) {
    return nodegraph_variable_info(world, variable).tint;
}

static void nodegraph_step_label(ecs* world, entity node, char* label, uint size);

// a pin's type after its name, none if they're the same
static const char* nodegraph_pin_type(NodegraphPinInfo info, const char* name) {
    return info.type && strcmp(info.type, name) ? info.type : NULL;
}

static void nodegraph_pin_label(ecs* world, entity pin, NodegraphPinInfo info, char* label, uint size) {
    char name[80], value[80];
    get_editor_entity_label(world, pin, name, sizeof(name));
    if (info.source && zox_has(info.source, NodeOutput)) {
        nodegraph_step_label(world, zox_get_parent(world, info.source), value, sizeof(value));
    } else if (info.source) {
        get_editor_entity_label(world, info.source, value, sizeof(value));
    } else {
        nodegraph_variable_value(world, pin, value, sizeof(value));
    }
    const char* type = nodegraph_pin_type(info, name);
    snprintf(label, size, "%s%s%s%s%s", name, type ? " / " : "", type ? type : "",
        value[0] ? (info.source ? " <- " : " = ") : "", value);
}

static void nodegraph_pin_caption(ecs* world, entity pin, NodegraphPinInfo info, char* label, uint size) {
    char name[80];
    get_editor_entity_label(world, pin, name, sizeof(name));
    const char* type = nodegraph_pin_type(info, name);
    snprintf(label, size, "%s%s%s%s", name, type ? " / " : "", type ? type : "",
        !nodegraph_pin_variable(world, pin, info) ? "" : zox_has(pin, NodeOutput) ? " ->" : " <-");
}

static const char* const* nodegraph_value_options(ecs* world, entity target, byte* count) {
    const char* const* options = model_nodegraph_pin_options(world, target, count);
    if (!options && zox_has(target, NodeVariable)) {
        entity_array_d* inputs = nodegraph_variable_pins(world, target);
        for (size_t i = 0; !options && i < inputs->size; i++) {
            options = model_nodegraph_pin_options(world, inputs->data[i], count);
        }
        dispose_entity_array_d(inputs);
    }
    return options;
}

static void nodegraph_step_label(ecs* world, entity node, char* label, uint size) {
    if (brain_view_part(world, node)) {
        brain_view_label(world, node, label, size);
        return;
    }
    if (zox_has(node, ZoxName) && !zox_has(node, ModelEndNode)) {
        get_editor_entity_label(world, node, label, size);
        return;
    }
    const struct { entity tag; const char* name; } kinds[] = {
        { zox_id(FillNode), "fill" }, { zox_id(FillShape2Node), "fill shape" },
        { zox_id(NoiseNode), "noise" }, { zox_id(VaryNode), "vary" }, { zox_id(BorderNode), "border" },
        { zox_id(BevelNode), "bevel" }, { zox_id(OutlineNode), "outline" },
        { zox_id(GradientNode), "gradient" },
        { zox_id(WaterNode), "water" }, { zox_id(TextureOutputNode), "output" }, { zox_id(ModelEndNode), "output" },
    };
    for (uint i = 0; i < sizeof(kinds) / sizeof(*kinds); i++) {
        if (zox_has_id(node, kinds[i].tag)) {
            snprintf(label, size, "%s", kinds[i].name);
            return;
        }
    }
    get_editor_entity_label(world, node, label, size);
}

static byte nodegraph_edit_value(ecs* world, entity target, const char* text) {
    if (!zox_valid(target) || (zox_has(target, NodeInput) && !nodegraph_pin_info(world, target).editable) ||
        nodegraph_variable_parse(world, target, text) != 2) {
        return 0;
    }
    node_graph_edited(world, target);
    return 1;
}

// a variable's or a pin's own value as typed, one of its options if it has them; 1 if it changed
static byte nodegraph_set_value(ecs* world, entity target, const char* text) {
    byte count;
    nodegraph_value_options(world, target, &count);
    double selection;
    return (!count || nodegraph_parse_values(text, &selection, 1, 0, count - 1, 1)) && nodegraph_edit_value(world, target, text);
}

// what a pin, a variable or a white socket says when it's pointed at: "of: Geometry", then what's on it
static void nodegraph_pin_says(ecs* world, entity e, char* text, uint size) {
    char name[80], value[256] = "";
    if (!zox_has(e, NodeInput) && !zox_has(e, NodeOutput) && !zox_has(e, NodeVariable)) {
        snprintf(text, size, "%s", zox_has(e, Node) ? "what runs before or after it" : "what runs first");
        return;
    }
    const byte variable = zox_has(e, NodeVariable);
    const NodegraphPinInfo info = variable ? nodegraph_variable_info(world, e) : nodegraph_pin_info(world, e);
    const char* type = variable ? nodegraph_variable_type_name(world, e) : "";
    type = type[0] ? type : info.type ? info.type : "any";
    get_editor_entity_label(world, e, name, sizeof(name));
    if (variable || !info.source) {
        nodegraph_variable_value(world, e, value, sizeof(value));
    } else if (zox_has(info.source, NodeOutput)) {
        nodegraph_step_label(world, zox_get_parent(world, info.source), value, sizeof(value));
    } else {
        get_editor_entity_label(world, info.source, value, sizeof(value));
    }
    const char* how = variable || !info.source ? "= " : zox_has(e, NodeInput) ? "from " : "to ";
    snprintf(text, size, "%s: %s%s%s%s", name, type, value[0] ? "\n" : "", value[0] ? how : "", value);
}

// a socket's or a variable's dot's. A pin's name and its tag have it written on them: only once they're too small to read
byte nodegraph_pin_tooltip(ecs* world, const TooltipEventData* data) {
    const entity ui = data->ui, of = zox_valid(ui) ? zox_get_link(world, ui, NodegraphSocketLink) : 0;
    const entity e = of ? of : zox_valid(ui) && zox_has(ui, Target) ? zox_getv(ui, Target) : 0;
    const entity list = zox_valid(ui) ? zox_get_parent(world, ui) : 0;
    if (!zox_valid(e) || (!of && zox_valid(list) && zox_has(list, ListZoom) && zox_getv(list, ListZoom) > nodegraph_read_zoom)) {
        return 0;
    }
    char text[TooltipText_length];
    nodegraph_pin_says(world, e, text, sizeof(text));
    set_tooltip_text(world, ui, data->tooltip, text);
    return 1;
}
