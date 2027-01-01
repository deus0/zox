// a brain drawn into the window's pan view: its neurons, the wires between them, its own panel on the left and the picked neuron's on the right

static void brain_fill_picture(ecs* world, entity list, entity cluster, int2 at) {
    const int count = zox_get(cluster, ClusterEnds)->length;
    const int wide = int_max(1, (int) ceilf(sqrtf(2.0f * count))), high = (count + wide - 1) / wide;
    const int side = int_max(1, int_min(brain_picture.x / wide, brain_picture.y / high));
    const entity e = spawn_ui(world, prefab_element, list, float2_half, at, (int2) { wide * side, high * side }, (int2) { wide, high });
    nodegraph_view_layer(world, list, e, 4);
    zox_add(e, BrainPicture);
    zox_setv(e, Target, cluster);
    TextureData pixels = { 0 };
    initialize_TextureData(&pixels, wide * high);
    brain_picture_draw(world, cluster, &pixels);
    zox_set_ptr(e, TextureData, pixels);
    dispose_TextureData(&pixels);
    zox_add(e, TextureDirty);
}

// its card: its number and what it is, what it says on the right, its colour that
static void brain_fill_neuron(NodegraphFill* fill, NodegraphViewNode node) {
    ecs* world = fill->world;
    const entity list = fill->list;
    const entity e = node.node;
    const int2 at = nodegraph_node_position(world, fill->layout, node);
    char text[32];
    const entity card = spawn_nodegraph_role_button(world, list, "", at, brain_card, brain_font, zox_alignment_left, zox_id(PanelSurface), e);
    zox_add(card, BrainGlow);
    snprintf(text, sizeof(text), "%i", brain_view_number(world, e));
    brain_text(world, list, text, (int2) { at.x - brain_card.x / 2 + 12, at.y + 8 }, 48, nodegraph_view_font, zox_alignment_left, zox_id(PanelHeader));
    brain_view_what(world, e, text, sizeof(text));
    brain_text(world, list, text, (int2) { at.x - brain_card.x / 2 + 12, at.y - 9 }, brain_card.x - 24, 10, zox_alignment_left, zox_id(PanelHeader));
    const brain_field says = { .kind = brain_field_says };
    brain_field_text(world, e, says, text, sizeof(text));
    brain_shows(world, brain_text(world, list, text, (int2) { at.x + brain_card.x / 2 - 12, at.y + 8 }, 76, brain_font, zox_alignment_right,
        zox_id(PanelHeader)), e, says);
    for (int side = 0; side < 2; side++) {
        const entity socket = nodegraph_action_socket(world, list, (int2) { at.x + (side ? 1 : -1) * brain_card.x / 2, at.y },
            side && fill->source == e ? nodegraph_chosen_color : nodegraph_socket_color, e, side, (ClickEvent) { button_event_brain_socket });
        if (side) {
            zox_add(socket, NodegraphExecOutput);
        }
    }
    if (zox_has(e, Cluster)) {
        brain_fill_picture(world, list, e, (int2) { at.x, at.y - brain_card.y / 2 - 6 - brain_picture.y / 2 });
    }
}

// straight to one further on, else round under both
static void brain_fill_wire(NodegraphFill* fill, NodegraphViewNode from, NodegraphViewNode to, brain_wire wire, brain_wire_now now) {
    ecs* world = fill->world;
    const int2 a = nodegraph_node_position(world, fill->layout, from), b = nodegraph_node_position(world, fill->layout, to);
    const int2 start = { a.x + brain_card.x / 2, a.y - wire.steers * 6 }, end = { b.x - brain_card.x / 2, b.y - wire.steers * 6 };
    const byte layer = fill->layer + !wire.aside;
    entity lines[6 * panel_wire_lines];
    int count;
    if (end.x > start.x) {
        count = spawn_panel_wire(world, fill->list, (int2[]) { start, end }, 2, brain_wire_color(&wire, now), brain_wire_thickness(now.weight),
            layer, lines);
    } else {
        const int low = int_min(a.y, b.y) - fill->layout.below - 8;
        const int2 points[] = { start, { start.x + 18, start.y }, { start.x + 18, low }, { end.x - 18, low }, { end.x - 18, end.y }, end };
        count = spawn_panel_wire(world, fill->list, points, 6, brain_wire_color(&wire, now), brain_wire_thickness(now.weight), layer, lines);
    }
    for (int i = 0; i < count; i++) {
        zox_setv(lines[i], BrainWire, wire);
    }
}

static void brain_fill_wires(NodegraphFill* fill) {
    for (size_t i = 0; i < fill->nodes->size; i++) {
        for (size_t j = 0; j < fill->nodes->size; j++) {
            const NodegraphViewNode from = fill->nodes->data[i], to = fill->nodes->data[j];
            const byte aside = fill->selected && from.node != fill->selected && to.node != fill->selected;
            for (byte steers = 0; steers < 2; steers++) {
                const brain_wire_now now = steers ? brain_wire_steered(fill->world, to.node, from.node) :
                    brain_wire_heard(fill->world, to.node, from.node);
                if (now.links) {
                    brain_fill_wire(fill, from, to, (brain_wire) { from.node, to.node, steers, aside }, now);
                }
            }
        }
    }
}

// under the brain's panel
static void brain_fill_footing(NodegraphFill* fill, int2 at) {
    ecs* world = fill->world;
    const int2 size = { 57, 33 };
    const entity e = spawn_ui(world, prefab_element, fill->list, float2_half, (int2) { at.x, at.y - size.y * 3 / 2 }, (int2) { size.x * 3, size.y * 3 }, size);
    nodegraph_view_layer(world, fill->list, e, 4);
    zox_add(e, BrainFooting);
    zox_setv(e, Target, fill->root);
    TextureData pixels = { 0 };
    initialize_TextureData(&pixels, size.x * size.y);
    brain_footing_draw(world, fill->root, &pixels, size);
    zox_set_ptr(e, TextureData, pixels);
    dispose_TextureData(&pixels);
    zox_add(e, TextureDirty);
}

static void brain_fill_panel(NodegraphFill* fill, entity window, int top) {
    ecs* world = fill->world;
    const entity brain = fill->root;
    const byte held = zox_has(brain, BrainHeld);
    brain_rows rows = brain_rows_begin(world, fill->list, held ? "Brain, paused" : "Brain", brain, (int2) { fill->layout.left, top });
    brain_row_buttons(&rows, (const char* const[]) { held ? "Go" : "Pause", "Step" }, (const byte[]) { held ? brain_asks_go : brain_asks_pause,
        brain_asks_step }, 2);
    brain_row(&rows, brain_field_action, 0, 0);
    brain_row(&rows, brain_field_usual, 0, 0);
    brain_row(&rows, brain_field_rewarded, window, 0);
    if (zox_has(brain, Pendulum)) {
        brain_row(&rows, brain_field_lost, 0, 0);
    }
    brain_row(&rows, brain_field_rate, 0, 1);
    brain_row(&rows, brain_field_reward, 0, 1);
    brain_row_caption(&rows, brain_field_names[brain_field_line]);
    brain_row_value(&rows, 30, brain_panel_width - 76, (brain_field) { .kind = brain_field_line }, 1);
    brain_rows_end(&rows);
    if (zox_has(brain, Pendulum)) {
        brain_fill_footing(fill, (int2) { fill->layout.left, rows.at.y });
    }
}

// all [hearer] hears of [source]: the other end of it, its weight and its trace. The heaviest where one is a cluster, to be read only
static void brain_row_link(brain_rows* rows, entity hearer, entity source) {
    ecs* world = rows->world;
    const brain_wire_now now = brain_wire_heard(world, hearer, source);
    if (!now.links) {
        return;
    }
    const entity picked = rows->target;
    const byte many = zox_has(hearer, Cluster) || zox_has(source, Cluster);
    char caption[24];
    snprintf(caption, sizeof(caption), "%i", brain_view_number(world, picked == source ? hearer : source));
    rows->target = hearer;
    brain_row_caption(rows, caption);
    brain_row_value(rows, 0, 80, (brain_field) { brain_field_weight, source, now.index }, !many);
    if (many) {
        snprintf(caption, sizeof(caption), "of %i", now.links);
        brain_text(world, rows->list, caption, (int2) { rows->at.x + brain_panel_width / 2 - 10, rows->at.y + brain_row_step }, 76, 10,
            zox_alignment_right, zox_id(PanelInset));
    } else {
        brain_row_value(rows, brain_panel_width / 2 - 48, 76, (brain_field) { brain_field_trace, source, now.index }, 0);
    }
    rows->target = picked;
}

// over the first links
static void brain_row_links(brain_rows* rows, const char* caption) {
    const int y = rows->at.y;
    brain_text(rows->world, rows->list, "weight", (int2) { rows->at.x, y }, 80, 10, zox_alignment_centre, zox_id(PanelInset));
    brain_text(rows->world, rows->list, "trace", (int2) { rows->at.x + brain_panel_width / 2 - 10, y }, 76, 10, zox_alignment_right,
        zox_id(PanelInset));
    brain_row_caption(rows, caption);
}

// its place, while none is picked
static void brain_fill_unpicked(NodegraphFill* fill, int top) {
    brain_rows rows = brain_rows_begin(fill->world, fill->list, "No neuron picked", 0, (int2) { fill->layout.right, top });
    brain_row_caption(&rows, "click one to see");
    brain_row_caption(&rows, "what it hears");
    brain_rows_end(&rows);
}

// what's its own, whom it hears and who hears it, by which weight and with which trace
static void brain_fill_picked(NodegraphFill* fill, int top) {
    ecs* world = fill->world;
    const entity e = fill->selected;
    const byte cluster = zox_has(e, Cluster);
    char title[32];
    brain_view_label(world, e, title, sizeof(title));
    brain_rows rows = brain_rows_begin(world, fill->list, title, e, (int2) { fill->layout.right, top });
    for (brain_field_kind kind = brain_field_says; kind <= brain_field_rate; kind++) {
        if ((kind != brain_field_sense || zox_has(e, NeuronSense)) && (!cluster || kind == brain_field_says || kind == brain_field_rate)) {
            brain_row(&rows, kind, 0, !cluster);
        }
    }
    brain_row_links(&rows, "hears");
    for (size_t i = 0; i < fill->nodes->size; i++) {
        brain_row_link(&rows, e, fill->nodes->data[i].node);
    }
    brain_row_caption(&rows, "heard by");
    for (size_t i = 0; i < fill->nodes->size; i++) {
        brain_row_link(&rows, fill->nodes->data[i].node, e);
    }
    brain_rows_end(&rows);
}

void brain_view_fill(NodegraphFill* fill, entity window) {
    ecs* world = fill->world;
    const int top = brain_card.y / 2;
    fill->selected = zox_alive(fill->selected) ? fill->selected : 0;
    for (size_t i = 0; i < fill->nodes->size; i++) {
        brain_fill_neuron(fill, fill->nodes->data[i]);
    }
    brain_fill_wires(fill);
    brain_fill_panel(fill, window, top);
    if (fill->selected) {
        brain_fill_picked(fill, top);
    } else {
        brain_fill_unpicked(fill, top);
    }
    zox_setv(window, BrainDrawn, brain_shape(world, fill->root));
    zox_remove(window, BrainRedraw);
}

// its window as it opens: the brain has numbers and takes lines from now
void brain_view_opened(ecs* world, entity window, entity brain) {
    brain_open(world, brain);
    zox_setv(window, BrainDrawn, brain_shape(world, brain));
    zox_setv(window, BrainRewardSeen, 0);
}
