// tst: brain_window, a running brain opened from the inspector on whose it is and edited in the window by clicks and fields: its text is as if by hand
//  - a card a neuron and a wire for all one hears of another, the heavier the thicker
//  - live: what a sense says is on its card, by text and colour, with nothing drawn again
//  - one's output then another's input links them, again cuts it. A weight, a bias and a line of text are typed
//  - paused it stands still, a step is a frame. A neuron's added and one removed by the menu
entity zox_tst_nodegraph_view_open_row(ecs* world, entity canvas);      // tst/nodegraph_view.c
static entity brain_window_brain, brain_window_owner;

static entity brain_window_part(ecs* world, entity list, entity target, entity tag) {
    entity_array_d* parts = zox_children_collect(world, list, tag);
    entity found = 0;
    for (size_t i = 0; i < parts->size; i++) {
        found = zox_getv(parts->data[i], Target) == target ? parts->data[i] : found;
    }
    dispose_entity_array_d(parts);
    return found;
}

static entity brain_window_socket(ecs* world, entity list, entity e, byte output) {
    entity_array_d* sockets = zox_children_collect(world, list, zox_id(ClickEvent));
    entity found = 0;
    for (size_t i = 0; i < sockets->size; i++) {
        const entity socket = sockets->data[i];
        if (zox_getv(socket, ClickEvent) == &button_event_brain_socket && zox_get_link(world, socket, NodegraphSocketLink) == e &&
            zox_has(socket, NodegraphExecOutput) == output) {
            found = socket;
        }
    }
    dispose_entity_array_d(sockets);
    return found;
}

static entity brain_window_button(ecs* world, entity list, byte asks) {
    entity_array_d* buttons = zox_children_collect(world, list, zox_id(BrainAsks));
    entity found = 0;
    for (size_t i = 0; i < buttons->size; i++) {
        found = zox_getv(buttons->data[i], BrainAsks) == asks ? buttons->data[i] : found;
    }
    dispose_entity_array_d(buttons);
    return found;
}

// a value typed into a field and entered, 0 if it's not there
static byte brain_window_type(ecs* world, entity list, entity target, brain_field_kind kind, entity source, const char* text) {
    entity_array_d* fields = zox_children_collect(world, list, zox_id(NodegraphValueField));
    byte found = 0;
    for (size_t i = 0; i < fields->size && !found; i++) {
        const entity field = fields->data[i];
        const brain_field shows = zox_getv(field, BrainField);
        if (zox_getv(field, Target) == target && shows.kind == kind && shows.source == source) {
            input_field_set_value(world, field, text);
            zox_add(field, TextInputSubmitted);
            found = 1;
        }
    }
    dispose_entity_array_d(fields);
    return found;
}

static byte brain_window_ready(ecs* world) {
    static entity canvas, window, list, n[8];
    static int step, wires;
    static float said;
    const entity brain = brain_window_brain;
    zox_tst_progress(step);
    if (step == 0 && !zox_tst_ui_fixture_canvas(world)) {
        return 0;
    }
    const byte drawn = step > 3 && !zox_getv(window, NodegraphRedraw) && !zox_has(window, BrainRedraw) &&
        zox_getv(window, BrainDrawn) == brain_shape(world, brain);
    if (step > 3 && !drawn) {
        zox_tst_waiting = "the window drawn as the brain is";
        return 0;
    }
    switch (step) {
        case 0:
            zox_tst_mouse_end();
            canvas = get_editor_canvas(world);
            brain_window_brain = spawn_brain(world, prefab_brain);
            brain_window_owner = zox_new();
            zox_set_link(world, brain_window_owner, BrainLink, brain_window_brain);
            break;
        case 1:
            brain_open(world, brain);
            break;
        case 2: {
            static const char* const made[] = { "neuron 1 sense 0.8", "neuron 2 sense -0.5", "neuron 3 tanh", "hear 3 1 1", "hear 3 2 0.25", "cluster 4 8",
                "hear 4 3 0.5", "neuron 5-6", "hear 5-6 4 0.1", "act 5-6" };
            for (uint i = 0; i < sizeof(made) / sizeof(*made); i++) {
                brain_ask(world, brain, made[i]);
            }
            inspector_select_target(world, dbg_player, brain_window_owner);
            break;
        }
        case 3: {
            zox_tst_waiting = "the inspector's row that opens it";
            const entity row = zox_tst_nodegraph_view_open_row(world, canvas);
            window = get_canvas_nodegraph_window(world, canvas);
            if (row && !window && zox_get(brain, BrainNumbers)->length == 7) {
                on_element_clicked(world, dbg_player, row);
            }
            list = window ? get_editor_window_list(world, window) : 0;
            if (!list || !zox_has(window, BrainDrawn)) {
                return 0;
            }
            for (int i = 1; i < 7; i++) {
                n[i] = zox_get(brain, BrainNumbers)->value[i];
            }
            break;
        }
        case 4: {
            zox_tst_waiting = "its cards, live";
            const entity card = brain_window_part(world, list, n[1], zox_id(BrainGlow));
            const float before = said;
            said = neuron_signal(world, n[5], 0);
            if (!card || !color_equal(zox_getv(card, FillColor), brain_color(0.8f)) || !said || said != before) {
                return 0;       // lit by a sense that says 0.8, and what it says heard all the way to an output
            }
            entity_array_d* cards = zox_children_collect(world, list, zox_id(BrainGlow));
            entity_array_d* lines = zox_children_collect(world, list, zox_id(BrainWire));
            float thick[2] = { 0 };
            for (size_t i = 0; i < lines->size; i++) {
                const brain_wire wire = zox_getv(lines->data[i], BrainWire);
                if (wire.listener == n[3]) {
                    thick[wire.source == n[1]] = zox_getv(lines->data[i], LineThickness);
                }
            }
            wires = lines->size;
            zox_tst_check(cards->size == 6 && wires == 5, "[%zu] cards and [%i] wires, not [6] and [5]", cards->size, wires);
            zox_tst_check(thick[1] > thick[0] && thick[0] > 0, "a weight of 1 is [%f] thick, of a quarter [%f]", thick[1], thick[0]);
            dispose_entity_array_d(cards);
            dispose_entity_array_d(lines);
            zox_tst_check(!color_equal(zox_getv(brain_window_part(world, list, n[2], zox_id(BrainGlow)), FillColor), brain_color(0.5f)),
                "one that says less than nothing is as one that says more");
            on_element_clicked(world, dbg_player, brain_window_socket(world, list, n[1], 1));
            break;
        }
        case 5:
            zox_tst_waiting = "a neuron's output picked";
            if (zox_get_link(world, window, NodegraphSourceLink) != n[1]) {
                return 0;
            }
            on_element_clicked(world, dbg_player, brain_window_socket(world, list, n[5], 0));
            break;
        case 6:
            zox_tst_waiting = "a link by two clicks";
            if (!brain_wire_heard(world, n[5], n[1]).links) {
                return 0;
            }
            on_element_clicked(world, dbg_player, brain_window_socket(world, list, n[2], 1));
            break;
        case 7:
            if (zox_get_link(world, window, NodegraphSourceLink) != n[2]) {
                return 0;
            }
            zox_tst_check(fabsf(neuron_signal(world, n[5], 0) - said - 0.4f) < 0.01f, "linked to one at 0.8 by 0.5 it says [%f], [%f] before",
                neuron_signal(world, n[5], 0), said);
            on_element_clicked(world, dbg_player, brain_window_socket(world, list, n[3], 0));
            break;
        case 8:
            zox_tst_waiting = "a link cut by two clicks";
            if (brain_wire_heard(world, n[3], n[2]).links) {
                return 0;
            }
            on_element_clicked(world, dbg_player, brain_window_part(world, list, n[3], zox_id(BrainGlow)));
            break;
        case 9:
            zox_tst_waiting = "the picked neuron's panel";
            if (!brain_window_type(world, list, n[3], brain_field_weight, n[1], "2") ||
                !brain_window_type(world, list, n[3], brain_field_bias, 0, "0.25") ||
                !brain_window_type(world, list, brain, brain_field_line, 0, "neuron 6 hold 0.5")) {
                return 0;
            }
            break;
        case 10:
            zox_tst_waiting = "what was typed";
            if (brain_wire_heard(world, n[3], n[1]).weight != 2 || !zox_has(n[3], NeuronBias) || !zox_has(n[6], NeuronHold)) {
                return 0;
            }
            on_element_clicked(world, dbg_player, brain_window_button(world, list, brain_asks_pause));
            break;
        case 11:
            zox_tst_waiting = "it paused";
            if (!zox_has(brain, BrainHeld) || !brain_window_button(world, list, brain_asks_go)) {
                return 0;
            }
            zox_setm(n[1], NeuronSense, 0.2f);
            brain_ask(world, brain, "neuron 5 threshold 0.01");
            break;
        case 12:
            zox_tst_waiting = "an edit while paused";
            if (!zox_has(n[5], NeuronThreshold)) {
                return 0;
            }
            zox_tst_check(neuron_signal(world, n[1], 0) == 0.8f, "paused, a sense says [%f] now", neuron_signal(world, n[1], 0));
            on_element_clicked(world, dbg_player, brain_window_button(world, list, brain_asks_step));
            break;
        case 13:
            zox_tst_waiting = "a step";
            if (neuron_signal(world, n[1], 0) != 0.2f || !zox_has(brain, BrainHeld)) {
                return 0;
            }
            zox_tst_check(neuron_signal(world, n[3], 0) > tanhf(1.8f), "a frame on, the next has heard it already");
            brain_view_menu(world, list, brain, 0, (int2) { 0, -200 }, 0);
            break;
        case 14: {
            zox_tst_waiting = "the menu";
            const entity item = brain_window_button(world, list, brain_asks_neuron);
            if (!item) {
                return 0;
            }
            on_element_clicked(world, dbg_player, item);
            break;
        }
        case 15:
            zox_tst_waiting = "a neuron added";
            if (zox_get(brain, BrainNumbers)->length != 8) {
                return 0;
            }
            n[7] = zox_get(brain, BrainNumbers)->value[7];
            brain_view_menu(world, list, brain, n[2], (int2) { 0, -200 }, 0);
            break;
        case 16: {
            const entity item = brain_window_button(world, list, brain_asks_remove);
            if (!item) {
                return 0;
            }
            on_element_clicked(world, dbg_player, item);
            break;
        }
        default:
            zox_tst_waiting = "a neuron removed";
            return !zox_alive(n[2]) && brain_window_part(world, list, n[7], zox_id(BrainGlow)) != 0;
    }
    step++;
    return 0;
}

static void brain_window_check(ecs* world) {
    static const char* const wanted[] = { "neuron 1 sense 0.2", "neuron 3 tanh bias 0.25", "cluster 4 8", "neuron 5 threshold 0.01", "neuron 6 hold 0.5", "neuron 7 tanh",
        "hear 3 1 2", "hear 5 1 0.5", "act 5 1", "act 6 1" };
    FILE* text = tmpfile();
    zox_tst_check(text != NULL, "no file to write it in");
    if (!text) {
        return;
    }
    write_brain(world, brain_window_brain, zox_get(brain_window_brain, BrainNumbers), neural_last(), 0, text);
    rewind(text);
    char line[256];
    uint found = 0;
    while (fgets(line, sizeof(line), text)) {
        line[strcspn(line, "#\n")] = 0;
        for (int i = strlen(line); i && line[i - 1] == ' '; i--) {
            line[i - 1] = 0;
        }
        zox_tst_check(strncmp(line, "hear 3 2", 8) && strncmp(line, "neuron 2", 8), "it still has [%s]", line);
        found += found < sizeof(wanted) / sizeof(*wanted) && !strcmp(line, wanted[found]);
    }
    zox_tst_check(found == sizeof(wanted) / sizeof(*wanted), "its text has no [%s] where it should", wanted[found % (sizeof(wanted) / sizeof(*wanted))]);
    fclose(text);
    zox_delete(brain_window_owner);
    zox_delete(brain_window_brain);
}
