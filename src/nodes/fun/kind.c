// A node's kind is a tag on it, and what all of a kind share is on that tag: how it's written (NodeLine), what it works out (NodeNumber)
// the tag of a node that says its kind, 0 if it has none
entity node_kind(ecs* world, entity node) {
    return zox_get_id_with(world, node, zox_id(NodeLine));
}

// a kind as it's written and shown: its tag's words in lower case, its module's first and "Node" left out (ModelBlockBoxNode: block box)
void node_kind_word(ecs* world, entity kind, char* word, int size) {
    const NodeLine* line = zox_has(kind, NodeLine) ? zox_get(kind, NodeLine) : NULL;
    if (line && line->word) {
        snprintf(word, size, "%s", line->word);
        return;
    }
    const char* tag = zox_get_name(kind);
    int length = 0, i = 1;
    while (tag[i] && !(tag[i] >= 'A' && tag[i] <= 'Z')) {
        i++;
    }
    i = strcmp(tag + i, "Node") ? i : 0;       // FillNode: fill
    for (; tag[i] && strcmp(tag + i, "Node") && length < size - 2; i++) {
        const byte upper = tag[i] >= 'A' && tag[i] <= 'Z';
        if (upper && length) {
            word[length++] = ' ';
        }
        word[length++] = upper ? tag[i] - 'A' + 'a' : tag[i];
    }
    word[length] = 0;
}

// the kind called word that has component, of kinds: 0 there's none
entity find_node_kind(ecs* world, const entity_array_d* kinds, const char* word, size_t length, entity component) {
    char is[32];
    for (size_t i = 0; i < kinds->size; i++) {
        if (zox_has_id(kinds->data[i], component)) {
            node_kind_word(world, kinds->data[i], is, sizeof(is));
            if (strlen(is) == length && !strncmp(is, word, length)) {
                return kinds->data[i];
            }
        }
    }
    return 0;
}

// the pin of a node's kind that has role, as its lines have it: NULL if it has none
static const NodeLineInput* node_kind_pin(ecs* world, entity node, entity role) {
    const entity kind = node_kind(world, node);
    const NodeLine* line = kind ? zox_get(kind, NodeLine) : NULL;
    for (byte i = 0; line && i < line->count; i++) {
        if (*line->inputs[i].at == role) {
            return &line->inputs[i];
        }
    }
    return NULL;
}

// whether a graph's variable may be wired to a node's pin of role (PinOut its output)
byte node_connects(ecs* world, entity variable, entity node, entity role) {
    const NodeLineInput* pin = node_kind_pin(world, node, role);
    pin = pin && pin->flags & node_line_output && !pin->carries ? node_kind_pin(world, node, zox_id(PinIn)) : pin;
    return pin && pin->carries && (zox_has_id(variable, *pin->carries) || (pin->other && zox_has_id(variable, *pin->other)));
}

// wires it, 0 and an error if it doesn't fit
byte node_wire(ecs* world, entity variable, entity node, entity role) {
    if (!node_connects(world, variable, node, role)) {
        zox_loge("[graph] [%s] doesn't fit [%s]'s [%s]", zox_get(variable, ZoxName)->value, zox_get(node, ZoxName)->value, zox_get_name(role));
        return 0;
    }
    if (role != zox_id(PinOut)) {
        wire_node_input(world, node, role, variable);
        return 1;
    }
    const entity pin = find_node_pin(world, node, zox_id(NodeOutput), role);
    zox_link(world, pin ? pin : spawn_node_output(world, node, role), VariableLink, variable);
    return 1;
}

// the name a node's input of role says, "" if it has none
const char* node_pin_text(ecs* world, entity node, entity role) {
    const entity pin = find_node_pin(world, node, zox_id(NodeInput), role);
    return pin && zox_has(pin, TextValue) ? zox_get(pin, TextValue)->value : "";
}
