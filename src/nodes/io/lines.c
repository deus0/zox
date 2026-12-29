// The short form of a graph's file, written by hand (doc/patterns/blocks.md): a line a node in the order they run, its kind, a label if it
//  has one, then its inputs by name; # starts a comment
//  - what can be written is on each kind's tag (NodeLine, com/lines.c), a module's own; the first line says what the file is (block, item, model)
//  - all wrong lines are said, with their file, their number and what was expected, then the file is refused whole
//  - nothing it makes is read back: a file loads in an observer, its graph there from the next merge
#define node_line_size 512
#define node_line_labels 64

typedef struct {
    ecs* world;
    const char* path;
    int number;                 // its line
    int errors;
    int wrong;                  // the first wrong line
    entity_array_d* kinds;      // with a NodeLine
    entity graph, last;
    const NodeLine* thing;
    int steps;
    byte colours;               // in the palette so far, node_line_unknown once they can't be told
    char labels[node_line_labels][32];      // a colour's, by its number less one
    NodeLineNames names;
} NodeLines;

// the graph's variable called name of type, made the first time it's asked for; 0 if there's one of another type, or no room
entity node_line_variable(ecs* world, const NodeLineAt* at, const char* name, entity type) {
    NodeLineNames* names = at->names;
    for (int i = 0; i < names->count; i++) {
        if (!strcmp(names->names[i], name)) {
            return names->types[i] == type ? names->variables[i] : 0;
        }
    }
    if (names->count == node_line_names) {
        return 0;
    }
    const entity e = spawn_node_variable(world, at->graph, name);
    static const double nothing[4] = { 0 };
    zox_set_id_bytes(e, type, zox_id_size(type), nothing);
    names->variables[names->count] = e;
    names->types[names->count] = type;
    snprintf(names->names[names->count++], sizeof(names->names[0]), "%s", name);
    return e;
}

// the one the lines before made, 0 if there's none of type; what there is in list (NULL to leave out)
entity find_node_line_variable(const NodeLineAt* at, const char* name, entity type, char* list, int size) {
    entity found = 0;
    int length = 0;
    for (int i = 0; i < at->names->count; i++) {
        if (at->names->types[i] == type) {
            found = !strcmp(at->names->names[i], name) ? at->names->variables[i] : found;
            length += list && length < size ? snprintf(list + length, size - length, "%s%s", length ? ", " : "", at->names->names[i]) : 0;
        }
    }
    return found;
}

static void node_lines_refuse(NodeLines* lines, const char* format, ...) {
    char text[1400];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    zox_loge("[graph] %s:%i: %s", lines->path, lines->number, text);
    lines->wrong = lines->errors++ ? lines->wrong : lines->number;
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

// the kinds a line can begin with, for one refused: the first line's, or graph's
static void node_lines_words(ecs* world, const NodeLines* lines, char* text, int size) {
    int length = 0;
    text[0] = 0;
    for (size_t i = 0; i < lines->kinds->size && length < size; i++) {
        const NodeLine* line = zox_get(lines->kinds->data[i], NodeLine);
        if (!line->word == !lines->thing || line->whole || (lines->thing && line->graph != lines->thing->graph)) {
            continue;
        }
        char word[32];
        node_kind_word(world, lines->kinds->data[i], word, sizeof(word));
        length += snprintf(text + length, size - length, "%s%s", length ? ", " : "", word);
    }
}

// the kind a line's words begin with, the longest that fits (surface, not a shorter one), its label what's left; 0 if there's none
static entity node_lines_kind(ecs* world, const NodeLines* lines, const char* words, const char** label) {
    entity found = 0;
    size_t longest = 0;
    for (size_t i = 0; i < lines->kinds->size; i++) {
        const NodeLine* line = zox_get(lines->kinds->data[i], NodeLine);
        if (!line->word == !lines->thing || (lines->thing && line->graph != lines->thing->graph)) {
            continue;
        }
        char word[32];
        node_kind_word(world, lines->kinds->data[i], word, sizeof(word));
        const size_t length = strlen(word);
        if (length > longest && !strncmp(words, word, length) && (!words[length] || words[length] == ' ')) {
            longest = length;
            found = lines->kinds->data[i];
        }
    }
    *label = words + longest + (words[longest] == ' ');
    return found;
}

// a palette colour by its number or its label, -1 if it's neither
static int node_lines_shade(const NodeLines* lines, const char* text) {
    char* end;
    const long number = strtol(text, &end, 10);
    if (end != text && !*end) {
        return number >= 0 && (lines->colours == node_line_unknown ? number <= UINT8_MAX : number <= lines->colours) ? (int) number : -1;
    }
    for (int i = 0; i < node_line_labels; i++) {
        if (text[0] && !strcmp(lines->labels[i], text)) {
            return i + 1;
        }
    }
    return -1;
}

static void node_lines_shades(const NodeLines* lines, char* text, int size) {
    int length = snprintf(text, size, "0 to cut");
    for (int i = 0; i < node_line_labels && length < size; i++) {
        if (lines->labels[i][0]) {
            length += snprintf(text + length, size - length, ", %s", lines->labels[i]);
        } else if (i < lines->colours && lines->colours < node_line_unknown) {
            length += snprintf(text + length, size - length, ", %i", i + 1);
        }
    }
}

// a value of input's type from text into value, 0 and what it takes in expected if it isn't one
static byte node_lines_value(const NodeLines* lines, const NodeLineInput* input, const char* text, NodegraphEntries* value, char* expected, int size) {
    if (input->flags & node_line_shade) {
        const int shade = node_lines_shade(lines, text);
        value->bytes[0] = (byte) shade;
        node_lines_shades(lines, expected, size);
        return shade >= 0;
    }
    if (input->words) {
        int length = 0;
        expected[0] = 0;
        for (int i = 0; input->words[i]; i++) {
            if (!strcmp(input->words[i], text)) {
                value->bytes[0] = (byte) i;
                return 1;
            }
            length += snprintf(expected + length, length < size ? size - length : 0, "%s%s", i ? ", " : "", input->words[i]);
        }
        return 0;
    }
    const NodegraphPropertyKind kind = nodegraph_property_kinds[input->type];
    snprintf(expected, size, kind.count > 1 ? "%i numbers with commas between, no spaces" : "a number", kind.count);
    if (kind.entry == tool_bytes) {
        snprintf(expected + strlen(expected), size - strlen(expected), ", each 0 to 255");
    }
    double numbers[nodegraph_property_entries];
    if (!nodegraph_parse_values(text, numbers, kind.count, kind.low, kind.high, kind.entry != tool_floats)) {
        return 0;
    }
    nodegraph_pack_values(kind, numbers, value);
    return 1;
}

// input of on set to text: its component's, or a pin made for it
static void node_lines_input(ecs* world, NodeLines* lines, entity on, const NodeLineInput* input, const char* label, const char* text) {
    char expected[1024];
    NodegraphEntries value = { 0 };
    if (input->set) {
        const NodeLineAt at = { lines->graph, on, label, &lines->names };
        expected[0] = 0;
        if (!input->set(world, &at, text, expected, sizeof(expected))) {
            node_lines_refuse(lines, "[%s=%s] takes %s", input->name, text, expected);
        }
        return;
    }
    if (!node_lines_value(lines, input, text, &value, expected, sizeof(expected))) {
        node_lines_refuse(lines, "[%s=%s] takes %s", input->name, text, expected);
        return;
    }
    if (zox_id_size(*input->at)) {
        zox_set_id_bytes(on, *input->at, zox_id_size(*input->at), &value);
        return;
    }
    const entity type = nodegraph_type_component(input->type);
    const entity pin = spawn_node_input_named(world, on, *input->at, input->name, 0, 0);
    zox_set_id_bytes(pin, type, zox_id_size(type), &value);
}

// words: a line's "name=value"s, split in place; each of line's inputs set, by what's written or its default
static void node_lines_inputs(ecs* world, NodeLines* lines, entity on, const NodeLine* line, const char* kind, const char* label, char* words) {
    const char* values[32] = { 0 };
    char takes[256] = "";
    int length = 0;
    for (byte i = 0; i < line->count; i++) {
        length += snprintf(takes + length, length < (int) sizeof(takes) ? sizeof(takes) - length : 0, "%s%s", i ? ", " : "", line->inputs[i].name);
    }
    for (char* word = strtok(words, " "); word; word = strtok(NULL, " ")) {
        char* value = strchr(word, '=');
        if (!value || !value[1]) {
            node_lines_refuse(lines, "[%s] has to be name=value, no spaces in it; [%s] takes %s", word, kind, takes[0] ? takes : "no inputs");
            continue;
        }
        *value++ = 0;
        byte i = 0;
        while (i < line->count && strcmp(line->inputs[i].name, word)) {
            i++;
        }
        if (i == line->count) {
            node_lines_refuse(lines, "[%s] has no input [%s], it takes %s", kind, word, takes[0] ? takes : "none");
        } else if (values[i]) {
            node_lines_refuse(lines, "[%s] is written twice", word);
        } else {
            values[i] = value;
        }
    }
    for (byte i = 0; i < line->count; i++) {
        const NodeLineInput* input = &line->inputs[i];
        if (values[i] || input->value) {
            node_lines_input(world, lines, on, input, label, values[i] ? values[i] : input->value);
        } else if (input->flags & node_line_needed) {
            node_lines_refuse(lines, "[%s] needs [%s]", kind, input->name);
        }
    }
    // its colours, for the lines after
    if (line->colours && lines->colours < node_line_unknown) {
        int added = line->colours;
        for (byte i = 0; added == node_line_counted && i < line->count; i++) {
            if (!strcmp(line->inputs[i].name, "count")) {
                added = atoi(values[i] ? values[i] : line->inputs[i].value);
            }
        }
        if (strchr(label, ' ')) {
            node_lines_refuse(lines, "[%s] is a colour's label, it has to be one word", label);
        } else if (label[0] && node_lines_shade(lines, label) >= 0) {
            node_lines_refuse(lines, "a colour is already called [%s]", label);
        } else if (added < node_line_unknown && lines->colours < node_line_labels) {
            snprintf(lines->labels[lines->colours], sizeof(lines->labels[0]), "%s", label);
        }
        lines->colours = added >= node_line_unknown || lines->colours + added >= node_line_unknown ? node_line_unknown : lines->colours + added;
    }
}

// a line, no comment or space at its ends: the first what the file is, the others a node each after the one before
static void node_lines_read(ecs* world, NodeLines* lines, char* text) {
    // its words, up to the one with the first =
    char* inputs = strchr(text, '=');
    while (inputs && inputs > text && inputs[-1] != ' ') {
        inputs--;
    }
    if (inputs && inputs > text) {
        inputs[-1] = 0;
    }
    const char* label = "";
    const entity kind = inputs == text ? 0 : node_lines_kind(world, lines, text, &label);
    if (!kind) {
        char words[1024];
        node_lines_words(world, lines, words, sizeof(words));
        node_lines_refuse(lines, lines->thing ? "[%s] is no node, a line begins with one of %s" :
            "[%s] doesn't say what the file is, the first line begins with one of %s", text, words);
        return;
    }
    const NodeLine* line = zox_get(kind, NodeLine);
    char word[32];
    node_kind_word(world, kind, word, sizeof(word));
    entity on;
    if (!lines->thing) {
        if (!label[0]) {
            node_lines_refuse(lines, "[%s] needs its name after it", word);
            return;
        }
        lines->thing = line;
        lines->graph = lines->last = on = line->begin(world, label);
        zox_add_id(on, kind);
    } else if (line->whole) {
        node_lines_refuse(lines, "[%s] can't be a line, only the editor's full form holds its settings", word);
        return;
    } else if (++lines->steps > node_stack_max) {
        node_lines_refuse(lines, "a graph has at most %i nodes", node_stack_max);
        return;
    } else {
        on = lines->thing->node(world, kind);
        if (label[0]) {
            char name[72];
            snprintf(name, sizeof(name), "%s %s", word, label);
            set_ZoxName(world, on, name);
        }
        new_link_single_node(world, lines->last, on);
        lines->last = on;
    }
    node_lines_inputs(world, lines, on, line, word, label, inputs ? inputs : text + strlen(text));
}

static char* node_lines_trim(char* text) {
    text[strcspn(text, "#\r\n")] = 0;
    for (char* c = text; *c; c++) {
        *c = *c == '\t' ? ' ' : *c;
    }
    while (*text == ' ') {
        text++;
    }
    for (size_t length = strlen(text); length && text[length - 1] == ' '; length--) {
        text[length - 1] = 0;
    }
    return text;
}

// is file the short form, not the full one (its first record "entity 0"): read again from its start after
byte nodegraph_is_lines(FILE* file) {
    char buffer[node_line_size];
    char* text = "";
    while (!text[0] && fgets(buffer, sizeof(buffer), file)) {
        text = node_lines_trim(buffer);
    }
    rewind(file);
    return text[0] && strncmp(text, "entity ", 7);
}

// the graph of a file in the short form, 0 if any line of it is wrong, the first of them in wrong (load_nodegraph)
entity load_nodegraph_lines(ecs* world, FILE* file, const char* path, int* wrong) {
    NodeLines lines = { .world = world, .path = path, .kinds = zox_each_collect(world, zox_id(NodeLine)) };
    char buffer[node_line_size];
    byte ended = 0;
    while (fgets(buffer, sizeof(buffer), file)) {
        lines.number++;
        if (!strchr(buffer, '\n') && strlen(buffer) == sizeof(buffer) - 1) {
            node_lines_refuse(&lines, "a line is at most %i letters", node_line_size - 2);
            break;
        }
        char* text = node_lines_trim(buffer);
        if (text[0]) {
            ended = lines.thing && lines.thing->end && !strncmp(text, lines.thing->end, strcspn(lines.thing->end, " "));
            node_lines_read(world, &lines, text);
            if (!lines.thing) {
                break;      // it isn't known what the others can be
            }
        }
    }
    if (lines.thing && !lines.steps) {
        node_lines_refuse(&lines, "it has no nodes, a line each after the first");
    } else if (lines.thing && lines.thing->end && !ended) {
        snprintf(buffer, sizeof(buffer), "%s", lines.thing->end);
        node_lines_read(world, &lines, buffer);
    }
    dispose_entity_array_d(lines.kinds);
    if (lines.errors && lines.graph) {
        zox_delete(lines.graph);
    }
    *wrong = lines.wrong;
    return lines.errors ? 0 : lines.graph;
}

// what's written of a graph's node

// pin's or on's value of input as text, 0 if it has none
static byte node_lines_text(ecs* world, const NodeLineInput* input, entity on, entity pin, const char labels[][32], char* text, int size) {
    const entity source = pin ? zox_get_link(world, pin, VariableLink) : 0;
    if (source) {
        // a colour from the theme: its pick's name (its variable's own when it's from code, for whoever tidies the file)
        const entity pick = zox_get_link(world, source, ValueLink);
        snprintf(text, size, "%s", zox_get(pick ? pick : source, ZoxName)->value);
        return 1;
    }
    const entity type = pin ? nodegraph_type_component(input->type) : *input->at;
    const void* value = zox_get_id(pin ? pin : on, type);
    if (!value) {
        return 0;
    }
    const byte first = *(const byte*) value;
    if (input->flags & node_line_shade && first && first <= node_line_labels && labels[first - 1][0]) {
        snprintf(text, size, "%s", labels[first - 1]);
    } else if (input->words) {
        snprintf(text, size, "%s", input->words[first]);
    } else {
        nodegraph_format_property(input->type, value, text, size);
        for (char* c = text; *c; c++) {
            *c = *c == ' ' ? ',' : *c;
        }
    }
    return 1;
}

// a pin of node a line can't hold: one its kind doesn't name, wired but to a colour, or a shape that isn't node's own; 0 if there's none
static entity node_lines_unheld(ecs* world, entity node, const NodeLine* line) {
    entity pins[node_variables_max];
    const uint count = zox_get_children_by_id(world, node, pins, node_variables_max, zox_id(NodeInput));
    for (uint i = 0; i < count; i++) {
        if (zox_get_link(world, pins[i], ValueLink) == node) {
            continue;
        }
        const NodeLineInput* held = NULL;
        for (byte j = 0; j < line->count && !held; j++) {
            held = zox_has_id(pins[i], *line->inputs[j].at) ? &line->inputs[j] : NULL;
        }
        if (!held || (zox_get_link(world, pins[i], VariableLink) && !held->set)) {
            return pins[i];
        }
    }
    return 0;
}

// on's inputs that aren't their defaults, " name=value" each, its colours counted and called by label
static void node_lines_write_inputs(ecs* world, const NodeLine* line, entity on, char* label, int label_size, byte* colours, char labels[][32], char* text, int size) {
    int length = 0, added = line->colours;
    text[0] = 0;
    for (byte i = 0; i < line->count; i++) {
        const NodeLineInput* input = &line->inputs[i];
        const byte is_pin = !input->text && !zox_id_size(*input->at);
        const entity pin = is_pin ? find_node_pin(world, on, zox_id(NodeInput), *input->at) : 0;
        char value[128];
        if ((is_pin && !pin) || !(input->text ? input->text(world, on, value, sizeof(value)) :
            node_lines_text(world, input, on, pin, labels, value, sizeof(value)))) {
            continue;
        }
        const entity variable = pin ? zox_get_link(world, pin, VariableLink) : 0;
        if (variable && !label[0]) {
            snprintf(label, label_size, "%s", zox_get(variable, ZoxName)->value);
        }
        if (added == node_line_counted && !strcmp(input->name, "count")) {
            added = atoi(value);
        }
        if (!input->value || strcmp(input->value, value)) {
            length += snprintf(text + length, length < size ? size - length : 0, " %s=%s", input->name, value);
        }
    }
    if (line->colours && *colours < node_line_labels) {
        for (char* c = label; *c; c++) {
            *c = *c == ' ' ? '_' : *c;       // one word
        }
        snprintf(labels[*colours], 32, "%s", label);
        *colours = int_min(node_line_unknown, *colours + added);
    }
}

static byte node_lines_write(ecs* world, FILE* file, const NodeLine* thing, entity node, entity kind, int step, byte* colours, char labels[][32]) {
    const NodeLine* line = kind ? zox_get(kind, NodeLine) : NULL;
    const entity unheld = line && !line->whole ? node_lines_unheld(world, node, line) : 0;
    if (!line || line->whole || unheld) {
        zox_loge("[graph] node %i [%s] can't be a line, only the full form holds it%s%s", step, zox_get(node, ZoxName)->value,
            unheld ? ": its input " : "", unheld ? zox_get(unheld, ZoxName)->value : "");
        return 0;
    }
    char text[node_line_size], word[32], label[64] = "";
    node_kind_word(world, kind, word, sizeof(word));
    const char* name = zox_get(node, ZoxName)->value;
    if (!strncmp(name, word, strlen(word)) && name[strlen(word)] == ' ') {
        snprintf(label, sizeof(label), "%s", name + strlen(word) + 1);
    }
    node_lines_write_inputs(world, line, node, label, sizeof(label), colours, labels, text, sizeof(text));
    char whole[node_line_size + 128];
    snprintf(whole, sizeof(whole), "%s%s%s%s", word, label[0] ? " " : "", label, text);
    if (thing->end && !strcmp(whole, thing->end)) {
        return 1;       // it's added as it's read
    }
    return fprintf(file, "%s\n", whole) > 0;
}

// writes graph to path in the short form, thing its first line's kind (BlockGraph) and name its name; 0 if a node of it can't be a line
byte save_nodegraph_lines(ecs* world, entity graph, entity thing, const char* name, const char* path) {
    entity nodes[node_stack_max];
    int count;
    const NodeLine* first = zox_get(thing, NodeLine);
    FILE* file = first && nodegraph_tool_chain(world, graph, nodes, &count) ? fopen(path, "w") : NULL;
    if (!file) {
        zox_loge("[graph] can't write [%s]", path);
        return 0;
    }
    entity_array_d* kinds = zox_each_collect(world, zox_id(NodeLine));
    char labels[node_line_labels][32] = { 0 };
    char text[node_line_size], label[64];
    byte colours = 0;
    snprintf(label, sizeof(label), "%s", name);
    node_lines_write_inputs(world, first, graph, label, sizeof(label), &colours, labels, text, sizeof(text));
    byte written = fprintf(file, "%s %s%s\n", first->word, name, text) > 0;
    for (int i = 0; i < count && written; i++) {
        entity kind = 0;
        for (size_t j = 0; j < kinds->size && !kind; j++) {
            const NodeLine* line = zox_get(kinds->data[j], NodeLine);
            kind = !line->word && zox_has_id(nodes[i], kinds->data[j]) ? kinds->data[j] : 0;
        }
        written = node_lines_write(world, file, first, nodes[i], kind, i + 1, &colours, labels);
    }
    dispose_entity_array_d(kinds);
    if (fclose(file) || !written) {
        remove(path);
        return 0;
    }
    return 1;
}
