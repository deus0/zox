// /graph: a node graph edited by lines, in the terminal or through the control pipe (debug/ins/control.c), with no window needed
//  - by the same functions as the nodegraph window's clicks (ins/nodegraph_edit.c): what they refuse it refuses, and a window
//    open on the graph is drawn again
//  - /graph <what> <graph> [..]; a graph by its name, its number or . for the one in the window; a node, a variable or a placed
//    one by its name or the number show gives it, its pin after a dot (box.size). _ for a space in a name
//  - one line a frame from the pipe: what a line makes is there for the next. A command owns no state, the reply says what it did
#define graph_command_usage "/graph list|new|load|show|kinds|add|variable|place|set|wire|unwire|link|name|delete|open|save"
#define graph_command_size 4000     // its reply's (ArgResult)
#define graph_command_word 64

typedef struct {
    ecs* world;
    entity player, graph;
    char* said;
    uint length;
    char words[3][graph_command_word];  // after the graph's
    const char* rest;                   // the line after words[0], a value of several words
} GraphCommand;

static void graph_command_say(GraphCommand* command, const char* format, ...) {
    va_list args;
    va_start(args, format);
    const int wrote = vsnprintf(command->said + command->length, graph_command_size - command->length, format, args);
    va_end(args);
    command->length = int_min(command->length + int_max(0, wrote), graph_command_size - 1);
}

// a name as it's asked for, any case, a _ for a space or itself
static byte graph_command_named(const char* name, const char* asked) {
    while (*name && (tolower((unsigned char) *name) == tolower((unsigned char) *asked) || (*name == ' ' && *asked == '_'))) {
        name++;
        asked++;
    }
    return !*name && !*asked;
}

// by its number or its name; what has neither, 0. Of two so called the first, and it says so
static entity graph_command_pick(GraphCommand* command, const entity_array_d* among, const char* word) {
    ecs* world = command->world;
    char name[96];
    entity found = 0;
    int count = 0;
    for (size_t i = 0; i < among->size; i++) {
        const entity e = among->data[i];
        const entity of = zox_has(e, VariableReference) ? zox_get_link(world, e, VariableLink) : e;
        snprintf(name, sizeof(name), "%u", (uint) e);
        if (!strcmp(name, word)) {
            return e;
        }
        if (zox_has(of, Node)) {
            nodegraph_step_label(world, of, name, sizeof(name));
        } else {
            get_editor_entity_label(world, of, name, sizeof(name));
        }
        if (graph_command_named(name, word)) {
            found = found ? found : e;
            count++;
        }
    }
    if (count > 1) {
        graph_command_say(command, "%i called %s, [%u] taken: its number says which\n", count, word, (uint) found);
    }
    return found;
}

// graphs edited, not the copies a window's preview runs
static entity_array_d* graph_command_graphs(ecs* world) {
    entity_array_d* all = zox_each_collect(world, zox_id(NodeGraph));
    entity_array_d* graphs = create_entity_array_d(initial_dynamic_array_size);
    for (size_t i = 0; i < all->size; i++) {
        const entity parent = zox_get_parent(world, all->data[i]);
        if (!zox_is_prefab(all->data[i]) &&
            (!zox_valid(parent) || zox_get_link(world, parent, NodegraphPreviewGraphLink) != all->data[i])) {
            entity_array_d_add(graphs, all->data[i]);
        }
    }
    dispose_entity_array_d(all);
    return graphs;
}

static entity graph_command_graph(GraphCommand* command, const char* word) {
    ecs* world = command->world;
    if (!strcmp(word, ".")) {
        const entity canvas = zox_valid(command->player) ? zox_get_link(world, command->player, CanvasLink) : 0;
        const entity window = zox_valid(canvas) ? get_canvas_nodegraph_window(world, canvas) : 0;
        const entity graph = window ? zox_getv(window, Target) : 0;
        return zox_valid(graph) && zox_has(graph, NodeGraph) ? graph : 0;
    }
    entity_array_d* graphs = graph_command_graphs(world);
    const entity graph = graph_command_pick(command, graphs, word);
    dispose_entity_array_d(graphs);
    return graph;
}

// its nodes in the order they run, then those not linked
static entity_array_d* graph_command_nodes(ecs* world, entity graph) {
    NodegraphViewNode_array_d* nodes = nodegraph_view_collect(world, graph);
    nodegraph_view_collect_loose(world, graph, nodes);
    entity_array_d* found = create_entity_array_d(initial_dynamic_array_size);
    for (size_t i = 0; i < nodes->size; i++) {
        entity_array_d_add(found, nodes->data[i].node);
    }
    dispose_NodegraphViewNode_array_d(nodes);
    return found;
}

static entity graph_command_node(GraphCommand* command, const char* word) {
    entity_array_d* nodes = graph_command_nodes(command->world, command->graph);
    const entity node = graph_command_pick(command, nodes, word);
    dispose_entity_array_d(nodes);
    return node;
}

static entity graph_command_child(GraphCommand* command, entity parent, entity kind, const char* word) {
    entity_array_d* children = zox_children_collect(command->world, parent, kind);
    const entity child = graph_command_pick(command, children, word);
    dispose_entity_array_d(children);
    return child;
}

// node.pin, a pin of a kind (NodeInput, NodeOutput); 0 if there's no such. node_out: its node, found with or without the pin
static entity graph_command_pin(GraphCommand* command, const char* word, entity kind, entity* node_out) {
    char node[graph_command_word];
    snprintf(node, sizeof(node), "%s", word);
    char* dot = strrchr(node, '.');
    if (!dot) {
        return 0;
    }
    *dot = 0;
    const entity e = graph_command_node(command, node);
    if (node_out) {
        *node_out = e;
    }
    return e ? graph_command_child(command, e, kind, dot + 1) : 0;
}

// what an input can be wired to: a variable, one placed (by its number) or node.pin
static entity graph_command_source(GraphCommand* command, const char* word) {
    const entity output = graph_command_pin(command, word, zox_id(NodeOutput), NULL);
    const entity variable = output ? output : graph_command_child(command, command->graph, zox_id(NodeVariable), word);
    return variable || !isdigit((unsigned char) word[0]) ? variable :
        graph_command_child(command, command->graph, zox_id(VariableReference), word);
}

static void graph_command_show_property(entity component, const char* label, const char* value, byte toggle, void* context) {
    (void) component;
    (void) toggle;
    graph_command_say(context, "\n  %s = %s", label, value);
}

static void graph_command_show_node(GraphCommand* command, entity node, byte whole) {
    ecs* world = command->world;
    char name[96], value[96];
    nodegraph_step_label(world, node, name, sizeof(name));
    graph_command_say(command, "%s[%u] %s", command->length ? "\n" : "", (uint) node, name);
    for (int side = 0; side < 2; side++) {
        entity_array_d* pins = zox_children_collect(world, node, side ? zox_id(NodeOutput) : zox_id(NodeInput));
        for (size_t i = 0; i < pins->size; i++) {
            const entity pin = pins->data[i], source = zox_get_link(world, pin, VariableLink);
            get_editor_entity_label(world, pin, name, sizeof(name));
            nodegraph_variable_value(world, pin, value, sizeof(value));
            graph_command_say(command, "%s%s%s", whole ? "\n  " : i || side ? ", " : ": ", side ? "out " : "", name);
            if (source) {
                get_editor_entity_label(world, source, value, sizeof(value));
                const entity from = zox_has(source, NodeOutput) ? zox_get_parent(world, source) : 0;
                graph_command_say(command, side ? " -> " : " <- ");
                if (from) {
                    graph_command_say(command, "%u.", (uint) from);
                }
                graph_command_say(command, "%s", value);
            } else if (value[0]) {
                graph_command_say(command, " = %s", value);
            }
        }
        dispose_entity_array_d(pins);
    }
    if (whole) {
        model_nodegraph_property_rows(world, node, graph_command_show_property, command);
    }
    zox_each_link(world, node, NodeLink, next) {
        graph_command_say(command, "%sthen [%u]", whole ? "\n  " : ", ", (uint) next);
    }
}

static void graph_command_show(GraphCommand* command) {
    ecs* world = command->world;
    const entity graph = command->graph;
    char label[256];
    if (command->words[0][0]) {
        const entity node = graph_command_node(command, command->words[0]);
        if (node) {
            graph_command_show_node(command, node, 1);
        } else {
            graph_command_say(command, "No such node");
        }
        return;
    }
    entity_array_d* variables = zox_children_collect(world, graph, zox_id(NodeVariable));
    entity_array_d* places = zox_children_collect(world, graph, zox_id(VariableReference));
    entity_array_d* nodes = graph_command_nodes(world, graph);
    get_editor_entity_label(world, graph, label, sizeof(label));
    graph_command_say(command, "[%u] %s: %u variables, %u nodes", (uint) graph, label, (uint) variables->size, (uint) nodes->size);
    zox_each_link(world, graph, NodeLink, start) {
        graph_command_say(command, ", starts [%u]", (uint) start);
    }
    for (size_t i = 0; i < variables->size; i++) {
        nodegraph_variable_label(world, variables->data[i], label, sizeof(label));
        graph_command_say(command, "\n[%u] variable %s", (uint) variables->data[i], label);
    }
    for (size_t i = 0; i < places->size; i++) {
        get_editor_entity_label(world, zox_get_link(world, places->data[i], VariableLink), label, sizeof(label));
        graph_command_say(command, "\n[%u] placed %s", (uint) places->data[i], label);
    }
    size_t shown = 0;
    for (; shown < nodes->size && command->length < graph_command_size - 600; shown++) {
        graph_command_show_node(command, nodes->data[shown], 0);
    }
    for (size_t i = shown; i < nodes->size && command->length < graph_command_size - 80; i++) {
        nodegraph_step_label(world, nodes->data[i], label, sizeof(label));
        graph_command_say(command, "%s[%u] %.40s", i == shown ? "\nand, by show <graph> <node>: " : ", ", (uint) nodes->data[i], label);
    }
    dispose_entity_array_d(nodes);
    dispose_entity_array_d(places);
    dispose_entity_array_d(variables);
}

typedef struct {
    const char* asked;
    entity component;
} GraphCommandProperty;

static void graph_command_find_property(entity component, const char* label, const char* value, byte toggle, void* context) {
    (void) value;
    (void) toggle;
    GraphCommandProperty* property = context;
    if (graph_command_named(label, property->asked)) {
        property->component = component;
    }
}

// a variable's value, a pin's own or a node's property; returns what changed, 0 and why if nothing did
static entity graph_command_set(GraphCommand* command) {
    ecs* world = command->world;
    const char* word = command->words[0];
    entity node = 0;
    const entity pin = graph_command_pin(command, word, zox_id(NodeInput), &node);
    const entity target = pin ? pin : node ? 0 : graph_command_child(command, command->graph, zox_id(NodeVariable), word);
    if (node && !pin) {
        GraphCommandProperty property = { strrchr(word, '.') + 1, 0 };
        model_nodegraph_property_rows(world, node, graph_command_find_property, &property);
        if (property.component) {
            if (model_nodegraph_edit_property(world, node, property.component, command->rest) != 2) {
                graph_command_say(command, "It can't be that, or it is already");
                return 0;
            }
            node_graph_edited(world, node);
            return node;
        }
    }
    if (!target) {
        graph_command_say(command, "No such variable, pin or property");
        return 0;
    }
    if (pin && zox_get_link(world, pin, VariableLink)) {
        graph_command_say(command, "It's wired, unwire it first");
        return 0;
    }
    if (!nodegraph_set_value(world, target, command->rest)) {
        graph_command_say(command, "It can't be that, or it is already");
        return 0;
    }
    return target;
}

// the graph's: 1 if it changed, run again for its preview if it's 2
static byte graph_command_edit(GraphCommand* command, const char* what) {
    ecs* world = command->world;
    const entity graph = command->graph;
    char (*words)[graph_command_word] = command->words;
    int2 at;
    const byte placed = sscanf(command->rest, "%i %i", &at.x, &at.y) == 2;
    if (!strcmp(what, "add")) {
        byte kind = 0;
        // of those the graph can have: a texture has a fill too
        while (kind < node_kinds_count && !(graph_command_named(node_kinds[kind].name, words[0]) &&
            (!node_kinds[kind].graph_type || zox_has_id(graph, node_kinds[kind].graph_type)))) {
            kind++;
        }
        const byte first = !zox_get_link(world, graph, NodeLink);
        const entity node = nodegraph_add_node(world, graph, kind, placed ? &at : NULL);
        if (node) {
            graph_command_say(command, "Added [%u] %s", (uint) node, node_kinds[kind].name);
        } else {
            graph_command_say(command, "No such kind in this graph, /graph kinds <graph> lists them");
        }
        return node ? 1 + first : 0;
    }
    if (!strcmp(what, "variable")) {
        for (uint i = 0; i < nodegraph_variable_types_count; i++) {
            if (graph_command_named(nodegraph_variable_types[i].name, words[0])) {
                const entity variable = nodegraph_add_variable(world, graph, nodegraph_variable_types[i].kind,
                    words[1][0] ? words[1] : NULL);
                if (variable) {
                    graph_command_say(command, "Added [%u]", (uint) variable);
                } else {
                    graph_command_say(command, "It has one so called, or as many as it can");
                }
                return variable != 0;
            }
        }
        graph_command_say(command, "variable <graph> vector|byte|integer|float|color|float_vector|range [name]");
        return 0;
    }
    if (!strcmp(what, "place")) {
        const entity node = graph_command_node(command, words[0]);
        const entity variable = node ? 0 : graph_command_child(command, graph, zox_id(NodeVariable), words[0]);
        const entity moved = node || variable ? node : graph_command_child(command, graph, zox_id(VariableReference), words[0]);
        if (!placed || (!variable && !moved)) {
            graph_command_say(command, placed ? "No such node or variable" : "place <graph> <node or variable> x y");
            return 0;
        }
        if (moved) {
            zox_setv(moved, NodegraphPlace, at);
        }
        graph_command_say(command, "%s [%u]", moved ? "Moved" : "Placed",
            (uint) (moved ? moved : nodegraph_place_variable(world, graph, variable, at)));
        return 1;
    }
    if (!strcmp(what, "set")) {
        const entity changed = graph_command_set(command);
        if (changed) {
            graph_command_say(command, "Set");
        }
        return changed ? 1 + nodegraph_affects_preview(world, graph, changed) : 0;
    }
    if (!strcmp(what, "wire") || !strcmp(what, "unwire")) {
        const byte on = what[0] == 'w';
        const entity source = on ? graph_command_source(command, words[0]) : 0;
        const entity input = graph_command_pin(command, words[on], zox_id(NodeInput), NULL);
        if (!input || (on && !source)) {
            graph_command_say(command, input ? "No such variable or output" : "No such input, it's <node>.<pin>");
            return 0;
        }
        if (!nodegraph_wire(world, input, source)) {
            graph_command_say(command, on ? "It doesn't take that: its type, or it runs too late" : "It isn't wired");
            return 0;
        }
        graph_command_say(command, on ? "Wired" : "Unwired");
        return 2;
    }
    if (!strcmp(what, "link")) {
        const entity from = !strcmp(words[0], "start") ? graph : graph_command_node(command, words[0]);
        const entity to = graph_command_node(command, words[1]);
        entity next = 0;
        zox_each_link(world, from, NodeLink, e) {
            next = e == to ? e : next;
        }
        if (!from || !to || !nodegraph_change_execution(world, graph, from, to)) {
            graph_command_say(command, from && to ? "It can't run after that" : "No such node (start is the graph's)");
            return 0;
        }
        graph_command_say(command, next ? "Unlinked" : "Linked");
        return 2;
    }
    if (!strcmp(what, "name")) {
        const entity variable = graph_command_child(command, graph, zox_id(NodeVariable), words[0]);
        if (!variable || !nodegraph_rename_variable(world, variable, command->rest)) {
            graph_command_say(command, variable ? "Another has that name" : "No such variable");
            return 0;
        }
        graph_command_say(command, "Named");
        return 1;
    }
    if (!strcmp(what, "delete")) {
        entity victim = graph_command_node(command, words[0]);
        victim = victim ? victim : graph_command_child(command, graph, zox_id(NodeVariable), words[0]);
        victim = victim ? victim : graph_command_child(command, graph, zox_id(VariableReference), words[0]);
        if (!victim) {
            graph_command_say(command, "No such node or variable");
            return 0;
        }
        const byte runs = nodegraph_affects_preview(world, graph, victim);
        nodegraph_remove(world, graph, victim);
        graph_command_say(command, "Deleted");
        return 1 + runs;
    }
    graph_command_say(command, graph_command_usage);
    return 0;
}

// those with no graph yet to edit, 0 if what's none of them
static byte graph_command_made(GraphCommand* command, const char* what, const char* word) {
    ecs* world = command->world;
    if (!strcmp(what, "list")) {
        entity_array_d* graphs = graph_command_graphs(world);
        char name[96];
        int shown = 0;
        for (size_t i = 0; i < graphs->size; i++) {
            get_editor_entity_label(world, graphs->data[i], name, sizeof(name));
            if (window_search_match(name, word)) {
                graph_command_say(command, "%s[%u] %s", shown++ ? "\n" : "", (uint) graphs->data[i], name);
            }
        }
        if (!shown) {
            graph_command_say(command, "No graphs");
        }
        dispose_entity_array_d(graphs);
        return 1;
    }
    const byte loads = !strcmp(what, "load");
    if ((!loads && strcmp(what, "new")) || !word[0]) {
        return 0;
    }
    entity graph;
    if (loads) {
        char path[512];
        const byte whole = strchr(word, '/') || strchr(word, '\\');
        snprintf(path, sizeof(path), whole ? "%s%s" : "%sgraphs/%s.graph", whole ? "" : resources_path, word);
        graph = load_nodegraph(world, 0, path);
    } else {
        graph = node_graph_spawn_new ? node_graph_spawn_new(world, word) : spawn_nodegraph(world, 0, word);
    }
    if (graph) {
        graph_command_say(command, "[%u] %s", (uint) graph, word);
    } else {
        graph_command_say(command, "It can't be read");
    }
    return 1;
}

static void graph_command_run(GraphCommand* command, const char* text) {
    ecs* world = command->world;
    char what[16] = "", graph[graph_command_word] = "";
    int past = 0, rest = 0;
    sscanf(text, "%15s %n%63s %n", what, &past, graph, &past);
    if (!what[0]) {
        graph_command_say(command, graph_command_usage);
        return;
    }
    char word[512] = "";        // a file's path is longer than a name
    sscanf(text, "%*s %511s", word);
    if (graph_command_made(command, what, strcmp(what, "load") ? graph : word)) {
        return;
    }
    command->graph = graph[0] ? graph_command_graph(command, graph) : 0;
    if (!command->graph) {
        graph_command_say(command, graph[0] ? "No such graph, /graph list" : graph_command_usage);
        return;
    }
    sscanf(text + past, "%63s %n%63s %63s", command->words[0], &rest, command->words[1], command->words[2]);
    command->rest = text + past + rest;
    if (!strcmp(what, "show")) {
        graph_command_show(command);
    } else if (!strcmp(what, "kinds")) {
        for (byte i = 0; i < node_kinds_count; i++) {
            if (!node_kinds[i].graph_type || zox_has_id(command->graph, node_kinds[i].graph_type)) {
                graph_command_say(command, "%s%s", command->length ? ", " : "", node_kinds[i].name);
            }
        }
    } else if (!strcmp(what, "save")) {
        char* path = nodegraph_file(world, command->graph);
        graph_command_say(command, save_nodegraph(world, command->graph, path) ? "Saved %s" : "It can't be written: %s", path);
        free(path);
    } else if (!strcmp(what, "open")) {
        const entity canvas = zox_valid(command->player) ? zox_get_link(world, command->player, CanvasLink) : 0;
        if (zox_valid(canvas)) {
            editor_open_graph(world, command->player, canvas, command->graph);
        }
        graph_command_say(command, zox_valid(canvas) ? "Opened" : "Nothing's drawn here to open it on");
    } else {
        const byte changed = graph_command_edit(command, what);
        if (changed) {
            nodegraph_show_edit(world, command->graph, changed > 1, 1);
        }
    }
}

static void graph_command_app_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        set_ArgUsage(world, spawn_arg(world, it->entities[i], "graph"), "/graph <what> <graph> [..]: list, show, add, wire, set, ...");
    }
}

static void graph_command_invoked(ecs* world, entity request) {
    const entity arg = zox_get_link(world, request, ArgLink);
    if (!zox_valid(arg) || strcmp(zox_getv(arg, ZoxName), "graph")) {
        return;
    }
    char said[graph_command_size] = "", text[sizeof(((ArgText*) 0)->value)];
    snprintf(text, sizeof(text), "%s", zox_get(request, ArgText)->value);
    GraphCommand command = { .world = world, .player = zox_players[0], .said = said };
    graph_command_run(&command, text);
    finish_arg(world, request, said);
}

static void graph_command_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        graph_command_invoked(world, it->entities[i]);
    }
}
