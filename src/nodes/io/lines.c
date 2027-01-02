// The short form of a graph's file, written by hand (doc/patterns/blocks.md): a line a node in the order they run, its kind, a label if it
//  has one, then its inputs by name; # starts a comment
//  - what can be written is on each kind's tag (NodeLine, com/lines.c), a module's own; the first line says what the file is (block, item, model)
//  - value name=text names a value, for sums in the lines after it (io/sums.c): what runs the file can give it another
//  - roll name=is,low,high names one that's another by its thing's seed (io/seeds.c)
//  - if=<number> on a line: at 0 it isn't there. each name=from,to, its lines, then next: those lines again for every whole number of them
//  - in a graph whose nodes pass what they make right to each other (a sound) it takes the name of a line before (NodeLineInput from)
//  - an input of a number takes the name of a number node before it (io/numbers.c) or of a value, in a graph that has them: a wire to it. $value is
//    what the file says, worked out as it's read; what's wired can be another as the graph runs
//  - all wrong lines are said, with their file, their number and what was expected, then the file is refused whole
//  - nothing it makes is read back: a file loads in an observer, its graph there from the next merge
#define node_line_size 512
#define node_line_labels 64

// a value from a line that runs this file's graph, for the first input called name in it (of the line labelled so: "red.brightness")
typedef struct {
    const char* name;
    const char* value;
    byte used;
    entity type;                // it's wired: what's on the wire (FloatValue), else 0
} NodeLineGiven;

// what a node of another file's takes of its own
#define node_line_file { "file", &zox_id(PinCalled), tool_text, NULL, node_line_needed }
static const NodeLineInput node_line_another_in[] = { node_line_file };
#define node_line_values 32      // most a file= line gives the lines of its file

// lines read again and again (each .. next)
#define node_line_loops 8
#define node_line_turns 256
typedef struct {
    const char* from;           // its first line's end
    int number;                 // that one's
    int values;                 // there were before it: those named in it are its turn's
    int now, last;
} NodeLineLoop;

typedef struct NodeLines {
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
    struct NodeLines* outer;    // the file whose line runs this one's graph, NULL for a graph of its own
    NodeLineGiven* given;
    int given_count;
    int seed;                   // its thing's own (io/seeds.c), 0 none
    NodeSumValues values;
    NodeLineLoop loops[node_line_loops];
    int loops_count;
    const char* at;             // where in the file's text it is
    entity changes, changes_type;       // what's on the first wire to its line's PinIn
} NodeLines;

// whether the numbers of a graph can be wired: to its values, or to number nodes
static inline byte node_line_wires(const NodeLine* thing) {
    return thing->numbers || thing->values;
}

// whether a kind's line can be in the graph a first line is of
static byte node_line_fits(const NodeLine* thing, const NodeLine* line) {
    return line->graph ? line->graph == thing->graph : thing->numbers;
}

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

// the kinds a line can begin with, for one refused: the first line's, or graph's
static void node_lines_words(ecs* world, const NodeLines* lines, char* text, int size) {
    int length = 0;
    text[0] = 0;
    for (size_t i = 0; i < lines->kinds->size && length < size; i++) {
        const NodeLine* line = zox_get(lines->kinds->data[i], NodeLine);
        if (!line->word == !lines->thing || line->whole || (lines->thing && !node_line_fits(lines->thing, line))) {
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
        if (!line->word == !lines->thing || (lines->thing && !node_line_fits(lines->thing, line))) {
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

// a type of a wire as it's said: GeometryValue a geometry
static void node_line_type_word(ecs* world, entity type, char* word, int size) {
    snprintf(word, size, "%s", zox_get_name(type));
    char* end = strstr(word, "Value");
    word[0] = tolower((byte) word[0]);
    if (end) {
        *end = 0;
    }
}

// the variable of a number called name: a number node's, or a value's of the file, made the first time it's wired; 0 if there's none of type
static entity node_lines_number(ecs* world, NodeLines* lines, const char* name, entity type) {
    const NodeLineAt at = { lines->graph, 0, "", &lines->names };
    const NodeSumValues* values = &lines->values;
    const int count = lines->loops_count ? lines->loops[0].values - 1 : values->count;       // an each's are other ones every turn
    entity variable = node_line_wires(lines->thing) ? find_node_line_variable(&at, name, type, NULL, 0) : 0;
    for (int i = 0; node_line_wires(lines->thing) && i < count && !variable; i++) {
        double numbers[3] = { 0 };
        const byte is = !strcmp(values->names[i], name) && (values->types[i] ? values->types[i] == type :
            nodegraph_parse_values(values->texts[i], numbers, type == zox_id(Float3Value) ? 3 : 1, -FLT_MAX, FLT_MAX, 0));
        variable = is ? node_line_variable(world, &at, name, type) : 0;
        if (variable) {
            const float3 value = { numbers[0], numbers[1], numbers[2] };
            zox_set_id_bytes(variable, type, zox_id_size(type), &value);
        }
    }
    return variable;
}

// names with commas between, a pin wired to each: input's, of what lines before made
static void node_lines_wires(ecs* world, NodeLines* lines, entity on, const NodeLineInput* input, const char* text) {
    const NodeLineAt at = { lines->graph, on, "", &lines->names };
    const entity types[] = { *input->carries, input->other ? *input->other : 0 };
    char names[node_line_size], there[512] = "", word[32];
    int count = 0;
    snprintf(names, sizeof(names), "%s", text);
    for (char* name = strtok(names, ","); name; name = strtok(NULL, ",")) {
        entity variable = 0, type = 0;
        for (int i = 0; i < 2 && types[i] && !variable; i++) {
            type = types[i];
            variable = find_node_line_variable(&at, name, type, there, sizeof(there));
        }
        if (!variable || ++count > int_max(1, input->most)) {
            node_line_type_word(world, types[0], word, sizeof(word));
            find_node_line_variable(&at, "", types[0], there, sizeof(there));
            node_lines_refuse(lines, "[%s=%s] takes %i of a %s a line before made: %s", input->name, text, int_max(1, input->most), word, there[0] ? there : "none is");
            return;
        }
        spawn_node_input_named(world, on, *input->at, input->name, variable, 0);
        if (*input->at == zox_id(PinIn) && !lines->changes) {
            lines->changes = variable;
            lines->changes_type = type;
        }
    }
}

// a node's output by its line's name, for the lines after to be wired to
static void node_lines_output_named(ecs* world, NodeLines* lines, entity on, const NodeLineInput* input, const char* label) {
    const entity pin = spawn_node_output(world, on, *input->at);
    NodeLineNames* names = &lines->names;
    const NodeLineAt at = { lines->graph, on, label, names };
    if (!label[0]) {
        return;         // none reads it
    }
    if (strchr(label, ' ') || names->count == node_line_names || find_node_line_variable(&at, label, *input->from, NULL, 0)) {
        node_lines_refuse(lines, "[%s] can't be its name: it's one word that no line before has, and a file has at most %i", label, node_line_names);
        return;
    }
    names->variables[names->count] = pin;
    names->types[names->count] = *input->from;
    snprintf(names->names[names->count++], sizeof(names->names[0]), "%s", label);
}

// an input wired to the node of the line before called text, its default still on it: 0 if there's none
static byte node_lines_wired(ecs* world, NodeLines* lines, entity on, const NodeLineInput* input, const char* text) {
    const NodeLineAt at = { lines->graph, on, "", &lines->names };
    const entity output = find_node_line_variable(&at, text, *input->from, NULL, 0);
    if (!output) {
        return 0;
    }
    const entity pin = spawn_node_input_named(world, on, *input->at, input->name, output, 0);
    const entity type = nodegraph_type_component(input->type);
    NodegraphEntries value = { 0 };
    char expected[256];
    if (input->value && node_lines_value(lines, input, input->value, &value, expected, sizeof(expected))) {
        zox_set_id_bytes(pin, type, zox_id_size(type), &value);
    }
    return 1;
}

// what a line's node makes, onto its label: with none it's what it works on, changed
static void node_lines_output(ecs* world, NodeLines* lines, entity on, const NodeLineInput* input, const char* label) {
    const NodeLineAt at = { lines->graph, on, label, &lines->names };
    const entity type = input->carries ? *input->carries : lines->changes_type;
    if (!type || (!label[0] && input->flags & node_line_unnamed)) {
        return;         // what it works on is wrong and said, or nothing's to read it
    }
    const entity variable = label[0] ? (strchr(label, ' ') ? 0 : node_line_variable(world, &at, label, type)) : lines->changes_type == type ? lines->changes : 0;
    if (!variable) {
        char word[32];
        node_line_type_word(world, type, word, sizeof(word));
        node_lines_refuse(lines, "[%s] can't be what it makes, a %s: that needs a name of one word after its kind, not one of something else", label, word);
        return;
    }
    zox_link(world, spawn_node_output(world, on, *input->at), VariableLink, variable);
}

// numbers with commas between, a pin for every one of input's type
static void node_lines_list(ecs* world, NodeLines* lines, entity on, const NodeLineInput* input, const char* text) {
    const NodegraphPropertyKind kind = nodegraph_property_kinds[input->type];
    const entity type = nodegraph_type_component(input->type);
    double numbers[256];
    int count = 1;
    for (const char* c = text; *c; c++) {
        count += *c == ',';
    }
    if (count % kind.count || count > input->most * kind.count || count > (int) (sizeof(numbers) / sizeof(*numbers)) ||
        !nodegraph_parse_values(text, numbers, count, kind.low, kind.high, kind.entry != tool_floats)) {
        node_lines_refuse(lines, "[%s=%s] takes numbers with commas between, %i each, 1 to %i of them", input->name, text, kind.count, input->most);
        return;
    }
    for (int i = 0; i < count; i += kind.count) {
        NodegraphEntries value = { 0 };
        nodegraph_pack_values(kind, numbers + i, &value);
        zox_set_id_bytes(spawn_node_input_named(world, on, *input->at, input->name, 0, 0), type, zox_id_size(type), &value);
    }
}

static entity node_lines_name(ecs* world, NodeLines* lines, entity on, entity role, const char* name, const char* text) {
    TextValue value = { 0 };
    if (strlen(text) >= sizeof(value.value)) {
        node_lines_refuse(lines, "[%s=%s] takes a name of at most %i letters", name, text, (int) sizeof(value.value) - 1);
        return 0;
    }
    snprintf(value.value, sizeof(value.value), "%s", text);
    const entity pin = spawn_node_input_named(world, on, role, name, 0, 0);
    zox_set_ptr(pin, TextValue, value);
    return pin;
}

// input of on set to text: its component's, or its pins made
static void node_lines_input(ecs* world, NodeLines* lines, entity on, const NodeLineInput* input, const char* label, const char* text) {
    char expected[1024] = "";
    NodegraphEntries value = { 0 };
    if (input->set) {
        const NodeLineAt at = { lines->graph, on, label, &lines->names };
        if (!input->set(world, &at, text, expected, sizeof(expected))) {
            node_lines_refuse(lines, "[%s=%s] takes %s", input->name, text, expected);
        }
        return;
    }
    if (input->flags & node_line_output) {
        (input->from ? node_lines_output_named : node_lines_output)(world, lines, on, input, label);
        return;
    }
    if (input->from && node_lines_wired(world, lines, on, input, text)) {
        return;
    }
    if (input->carries) {
        node_lines_wires(world, lines, on, input, text);
        return;
    }
    if (input->most) {
        node_lines_list(world, lines, on, input, text);
        return;
    }
    if (input->type == tool_text) {
        node_lines_name(world, lines, on, *input->at, input->name, text);
        return;
    }
    const entity type = nodegraph_type_component(input->type);
    const byte number = (input->type == tool_float || input->type == tool_float3) && !zox_id_size(*input->at);
    const entity wire = number ? node_lines_number(world, lines, text, type) : 0;
    if (wire) {
        spawn_node_input_named(world, on, *input->at, input->name, wire, 0);
        return;
    }
    if (!node_lines_value(lines, input, text, &value, expected, sizeof(expected))) {
        if (input->from) {
            const NodeLineAt at = { lines->graph, on, "", &lines->names };
            const int length = snprintf(expected, sizeof(expected), "a number or the name of a line before it: ");
            find_node_line_variable(&at, "", *input->from, expected + length, sizeof(expected) - length);
        }
        node_lines_refuse(lines, "[%s=%s] takes %s", input->name, text, expected);
        return;
    }
    if (zox_id_size(*input->at)) {
        zox_set_id_bytes(on, *input->at, zox_id_size(*input->at), &value);
        return;
    }
    const entity pin = spawn_node_input_named(world, on, *input->at, input->name, 0, 0);
    zox_set_id_bytes(pin, type, zox_id_size(type), &value);
}

// is a name that of a thing's own seed in this file: for its value of that name and its streams, not for the first input called so
static inline byte node_lines_is_seed(const NodeLines* lines, const char* name) {
    return lines->thing && lines->thing->seeds && !strcmp(name, "seed");
}

// what the line that runs this file gives for an input called name of the line labelled label, NULL if nothing or an earlier line had it
static NodeLineGiven* node_lines_given(NodeLines* lines, const char* name, const char* label) {
    const size_t length = strlen(label);
    for (int i = 0; i < lines->given_count; i++) {
        NodeLineGiven* g = &lines->given[i];
        if (!g->used && (!strcmp(g->name, name) || (length && !strncmp(g->name, label, length) && g->name[length] == '.' && !strcmp(g->name + length + 1, name)))) {
            g->used = 1;
            return g;
        }
    }
    return NULL;
}

// the next of a line's words, cut out of it, NULL at its end: a space ends one but not in quotes, which are taken off it
static char* node_lines_word(char** rest) {
    char* word = *rest + strspn(*rest, " "), *to = word, *at = word;
    for (byte quoted = 0; *at && (quoted || *at != ' '); at++) {
        if (*at == '"') {
            quoted = !quoted;
        } else {
            *to++ = *at;
        }
    }
    *rest = *at ? at + 1 : at;
    *to = 0;
    return at > word ? word : NULL;
}

#include "seeds.c"

// words: a line's "name=value"s, split in place; each of line's inputs set, by what's written or its default
static void node_lines_inputs(ecs* world, NodeLines* lines, entity on, const NodeLine* line, const char* kind, const char* label, char* words) {
    const char* values[line->count + 1];
    memset(values, 0, sizeof(values));
    char takes[256] = "";
    int length = 0;
    for (byte i = 0; i < line->count; i++) {
        length += snprintf(takes + length, length < (int) sizeof(takes) ? sizeof(takes) - length : 0, "%s%s", i ? ", " : "", line->inputs[i].name);
    }
    for (char* word = node_lines_word(&words); word; word = node_lines_word(&words)) {
        char* value = strchr(word, '=');
        if (!value || !value[1]) {
            node_lines_refuse(lines, "[%s] has to be name=value, one with spaces in \"quotes\"; [%s] takes %s", word, kind, takes[0] ? takes : "no inputs");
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
        const NodeLineGiven* given = node_lines_is_seed(lines, line->inputs[i].name) ? NULL : node_lines_given(lines, line->inputs[i].name, label);
        values[i] = given ? given->value : values[i];
        if (given && given->type) {
            node_lines_refuse(lines, "[%s] can't be wired from another file, only what a value line names", given->name);
        }
    }
    lines->changes = lines->changes_type = 0;
    for (byte i = 0; i < line->count; i++) {
        const NodeLineInput* input = &line->inputs[i];
        char seed[16];
        const char* value = input->flags & node_line_seeded ? node_lines_seeded(lines, line, kind, label, values, values[i], seed, sizeof(seed)) : values[i];
        if (value || input->value) {
            node_lines_input(world, lines, on, input, label, value ? value : input->value);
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

static entity node_lines_load(ecs* world, NodeLines* lines, FILE* file);

// one of what a line gives another file's values, a pin called the same: wired, or numbers or a name of its own
static entity node_lines_value_pin(ecs* world, NodeLines* lines, entity on, const NodeLineGiven* given) {
    const NodegraphPropertyType types[] = { tool_float, tool_float2, tool_float3 };
    const entity wire = given->type ? node_lines_number(world, lines, given->value, given->type) : 0;
    if (wire) {
        return spawn_node_input_named(world, on, zox_id(PinValue), given->name, wire, 0);
    }
    for (size_t i = 0; i < sizeof(types) / sizeof(*types); i++) {
        const NodegraphPropertyKind kind = nodegraph_property_kinds[types[i]];
        const entity type = nodegraph_type_component(types[i]);
        double numbers[3];
        NodegraphEntries value = { 0 };
        if (nodegraph_parse_values(given->value, numbers, kind.count, kind.low, kind.high, 0)) {
            nodegraph_pack_values(kind, numbers, &value);
            const entity pin = spawn_node_input_named(world, on, zox_id(PinValue), given->name, 0, 0);
            zox_set_id_bytes(pin, type, zox_id_size(type), &value);
            return pin;
        }
    }
    return node_lines_name(world, lines, on, zox_id(PinValue), given->name, given->value);
}

// where a path's own name begins, its folders before it
static int node_lines_folder(const char* path) {
    const char* slash = strrchr(path, '/'), *back = strrchr(path, '\\');
    slash = back > slash ? back : slash;
    return slash ? (int) (slash - path) + 1 : 0;
}

// another file's path by its name: the one beside this one, else the first of all those there are (Asset). The engine's are listed before a game's, so a
//  game's file is made of the engine's too
static void node_lines_path(ecs* world, const NodeLines* lines, const char* name, char* path, int size) {
    snprintf(path, size, "%.*s%s.graph", node_lines_folder(lines->path), lines->path, name);
    FILE* beside = fopen(path, "r");
    if (beside) {
        fclose(beside);
        return;
    }
    char file[96];
    snprintf(file, sizeof(file), "%s.graph", name);
    entity_array_d* assets = zox_each_collect(world, zox_id(Asset));
    for (size_t i = 0; i < assets->size; i++) {
        const char* own = zox_has(assets->data[i], FolderPath) ? zox_get(assets->data[i], FolderPath)->value : "";
        if (!strcmp(own + node_lines_folder(own), file)) {
            snprintf(path, size, "%s", own);
            break;
        }
    }
    dispose_entity_array_d(assets);
}

// a line that runs another file's graph: its own pins (file= its name, beside this one), and a pin for each value it gives that file. on's graph is a
//  copy of its own, so they're written on it as it's read. Its colours are this file's from here on, and its last line is this file's
static void node_lines_another(ecs* world, NodeLines* lines, entity on, const NodeLine* line, const char* kind, const char* label, char* words) {
    NodeLineGiven given[node_line_values * 2] = { 0 };
    char own_words[node_line_size] = "";
    int count = 0, length = 0;
    const char* name = NULL;
    for (char* word = strtok(words, " "); word; word = strtok(NULL, " ")) {
        char* value = strchr(word, '=');
        if (!value || !value[1] || count == node_line_values) {
            node_lines_refuse(lines, "[%s] has to be name=value, no spaces in it, %i of them at most", word, node_line_values);
            return;
        }
        *value++ = 0;
        byte own = 0;
        for (byte i = 0; i < line->count; i++) {
            own |= !strcmp(line->inputs[i].name, word);
        }
        name = !strcmp(word, "file") ? value : name;
        if (own) {
            length += snprintf(own_words + length, sizeof(own_words) - length, "%s%s=%s", length ? " " : "", word, value);
        } else {
            given[count++] = (NodeLineGiven) { .name = word, .value = value };
        }
    }
    if (name && strpbrk(name, "/\\.")) {
        node_lines_refuse(lines, "[file=%s] is the name of one beside this one, with no folder or ending", name);
        return;
    }
    node_lines_inputs(world, lines, on, line, kind, label, own_words);
    if (!name) {
        return;
    }
    // what this file's given by the line that runs it is before what it says itself. A wire is that line's file's: it goes no further than this one's values
    const int own = count;
    for (int i = 0; i < own; i++) {
        given[i].type = node_lines_number(world, lines, given[i].value, zox_id(FloatValue)) ? zox_id(FloatValue) :
            node_lines_number(world, lines, given[i].value, zox_id(Float3Value)) ? zox_id(Float3Value) : 0;
    }
    for (int i = 0; i < lines->given_count && count < node_line_values * 2; i++) {
        byte said = lines->given[i].used || lines->given[i].type || node_lines_is_seed(lines, lines->given[i].name);
        for (int j = 0; j < own && !said; j++) {
            if (!strcmp(given[j].name, lines->given[i].name)) {
                given[j].value = lines->given[i].value;
                given[j].type = 0;
                lines->given[i].used = said = 1;
            }
        }
        if (!said) {
            given[count++] = lines->given[i];
        }
    }
    // a thing's seed is that of all in it that's given none of its own
    char seed[16];
    byte seeded = !lines->seed || count == node_line_values * 2;
    for (int i = 0; i < own; i++) {
        seeded |= node_lines_is_seed(lines, given[i].name);
    }
    if (!seeded) {
        snprintf(seed, sizeof(seed), "%i", lines->seed);
        given[count++] = (NodeLineGiven) { .name = "seed", .value = seed };
    }
    entity pins[node_line_values];
    for (int i = 0; i < own; i++) {
        pins[i] = node_lines_value_pin(world, lines, on, &given[i]);
    }
    char path[1024];
    node_lines_path(world, lines, name, path, sizeof(path));
    for (const NodeLines* file = lines; file; file = file->outer) {
        if (!strcmp(file->path, path)) {
            node_lines_refuse(lines, "[file=%s] leads back to itself", name);
            return;
        }
    }
    FILE* file = fopen(path, "r");
    if (!file || !nodegraph_is_lines(file)) {
        node_lines_refuse(lines, "[file=%s] is no file in the short form: [%s]", name, path);
        if (file) {
            fclose(file);
        }
        return;
    }
    NodeLines* inner = calloc(1, sizeof(NodeLines));
    *inner = (NodeLines) { .world = world, .path = path, .kinds = lines->kinds, .colours = lines->colours, .outer = lines, .given = given, .given_count = count };
    memcpy(inner->labels, lines->labels, sizeof(lines->labels));
    const entity graph = node_lines_load(world, inner, file);
    fclose(file);
    lines->colours = inner->colours;
    memcpy(lines->labels, inner->labels, sizeof(lines->labels));
    // a wire to the variable it is in there
    for (int i = 0; graph && i < own; i++) {
        const NodeLineAt in = { graph, 0, "", &inner->names };
        const entity variable = given[i].type ? find_node_line_variable(&in, given[i].name, given[i].type, NULL, 0) : 0;
        if (variable) {
            zox_link(world, pins[i], GivenLink, variable);
        } else if (given[i].type && given[i].used) {
            node_lines_refuse(lines, "[%s] is wired, but no input in [file=%s] has it by its name alone (%s, not $%s)", given[i].name, name, given[i].name, given[i].name);
        }
    }
    free(inner);
    if (!graph) {
        node_lines_refuse(lines, "[file=%s] is wrong", name);
        return;
    }
    nodegraph_file_set(world, graph, path);
    for (int i = 0; i < own; i++) {
        if (!given[i].used && !node_lines_is_seed(lines, given[i].name)) {
            node_lines_refuse(lines, "[file=%s] has no line with an input [%s]", name, given[i].name);
        }
    }
    for (int i = own; i < count; i++) {
        for (int j = 0; j < lines->given_count; j++) {
            lines->given[j].used |= given[i].used && lines->given[j].name == given[i].name;
        }
    }
    // the graph's own child, not the node's: a node is as deep as it's far along (node_stack_max)
    zox_set_parent_non_fragment(world, graph, lines->graph);
    zox_link(world, on, NodeGraphLink, graph);
}

#define node_line_no_sum "[%s] can't be worked out, a sum is of numbers and values named before ($name), with + - * / %%, brackets and number nodes as functions. One that's wired is read by its name alone"
// value name=text ..: named for the lines after, by what this file's given or else as it's written. rolls: what's written is what it can be
static void node_lines_name_values(NodeLines* lines, char* words, byte rolls) {
    NodeSumValues* values = &lines->values;
    for (char* word = strtok(words, " "); word; word = strtok(NULL, " ")) {
        char* value = strchr(word, '=');
        const size_t length = value ? (size_t) (value - word) : 0;
        if (!length || !value[1] || node_sum_name(word) != length || length >= sizeof(values->names[0])) {
            node_lines_refuse(lines, "[%s] has to be name=value, its name of letters, numbers and _", word);
            continue;
        }
        *value++ = 0;
        if (node_sum_value(values, word, length) || values->count == node_sum_values) {
            node_lines_refuse(lines, values->count == node_sum_values ? "[%s] is one value too many" : "[%s] is a value already", word);
            continue;
        }
        const NodeLineGiven* given = node_lines_given(lines, word, "");
        char worked[node_line_size], wrong[128];
        if (!given && !node_sums(lines->world, lines->kinds, values, value, worked, sizeof(worked), wrong, sizeof(wrong))) {
            node_lines_refuse(lines, node_line_no_sum, wrong);
            continue;
        }
        if (!given && rolls && !node_lines_rolled(lines, word, worked, sizeof(worked))) {
            node_lines_refuse(lines, "[%s] has to be what it is with no seed, its lowest, its highest and a step if it has one, commas between, or words with | between", word);
            continue;
        }
        snprintf(worked, given ? sizeof(worked) : 0, "%s", given && !given->type ? given->value : "");
        value = worked;
        if (strlen(value) >= sizeof(values->texts[0])) {
            node_lines_refuse(lines, "[%s]'s value is too long", word);
            continue;
        }
        snprintf(values->names[values->count], sizeof(values->names[0]), "%s", word);
        values->types[values->count] = given ? given->type : 0;
        snprintf(values->texts[values->count++], sizeof(values->texts[0]), "%s", value);
    }
}

// each name=from,to: what's after it to its next is read for each, name its value then
static void node_lines_each(NodeLines* lines, char* words) {
    char* value = strchr(words, '=');
    const size_t length = value ? (size_t) (value - words) : 0;
    double ends[2];
    if (!length || node_sum_name(words) != length || length >= sizeof(lines->values.names[0]) || !nodegraph_parse_values(value + 1, ends, 2, -9999, 9999, 1)) {
        node_lines_refuse(lines, "[each %s] has to be name=from,to, two whole numbers", words);
        return;
    }
    *value = 0;
    if (lines->loops_count == node_line_loops || lines->values.count == node_sum_values || node_sum_value(&lines->values, words, length) || ends[1] - ends[0] >= node_line_turns) {
        node_lines_refuse(lines, "[%s] is a value already, or one each, value or turn too many", words);
        return;
    }
    NodeLineLoop* loop = &lines->loops[lines->loops_count++];
    *loop = (NodeLineLoop) { lines->at, lines->number, lines->values.count + 1, (int) ends[0], (int) ends[1] };
    snprintf(lines->values.names[lines->values.count], sizeof(lines->values.names[0]), "%s", words);
    lines->values.types[lines->values.count] = 0;
    snprintf(lines->values.texts[lines->values.count++], sizeof(lines->values.texts[0]), "%i", loop->now);
    // from over to: none of it, its next found by those in it
    for (int in = 1; loop->now > loop->last && in && *lines->at;) {
        char line[node_line_size];
        const size_t size = strcspn(lines->at, "\n");
        snprintf(line, sizeof(line), "%.*s", (int) size, lines->at);
        const char* text = node_lines_trim(line);
        in += !strncmp(text, "each ", 5) - !strcmp(text, "next");
        lines->at += in ? size + (lines->at[size] == '\n') : 0;
        lines->number += in != 0;
    }
}

static void node_lines_next(NodeLines* lines) {
    NodeLineLoop* loop = lines->loops_count ? &lines->loops[lines->loops_count - 1] : NULL;
    if (!loop) {
        node_lines_refuse(lines, "[next] with no each before it");
        return;
    }
    lines->values.count = loop->values;
    if (++loop->now > loop->last || lines->errors) {
        lines->values.count--;
        lines->loops_count--;
        return;
    }
    snprintf(lines->values.texts[loop->values - 1], sizeof(lines->values.texts[0]), "%i", loop->now);
    lines->at = loop->from;
    lines->number = loop->number;
}

// a line's if= taken out of it: 0 the line isn't there. A wrong one is said
static byte node_lines_if(NodeLines* lines, char* text) {
    char* word = strstr(text, " if=");
    if (!word) {
        return 1;
    }
    char* end = NULL;
    const double is = strtod(word + 4, &end);
    if (end == word + 4 || (*end && *end != ' ')) {
        node_lines_refuse(lines, "[%s] has to be a number, 0 leaves the line out", word + 1);
        return 0;
    }
    memmove(word, end, strlen(end) + 1);
    return is != 0;
}

// a line, no comment or space at its ends: the first what the file is, the others a node each after the one before
static void node_lines_read(ecs* world, NodeLines* lines, char* text) {
    char worked[node_line_size * 2], wrong[128];
    if (lines->thing && !strncmp(text, "value ", 6)) {
        node_lines_name_values(lines, text + 6, 0);
        return;
    }
    if (lines->thing && lines->thing->seeds && !strncmp(text, "roll ", 5)) {
        node_lines_name_values(lines, text + 5, 1);
        return;
    }
    if (lines->thing && !strcmp(text, "next")) {
        node_lines_next(lines);
        return;
    }
    if (strpbrk(text, "$(")) {
        if (!node_sums(world, lines->kinds, &lines->values, text, worked, sizeof(worked), wrong, sizeof(wrong))) {
            node_lines_refuse(lines, node_line_no_sum, wrong);
            return;
        }
        text = worked;
    }
    if (lines->thing && !strncmp(text, "each ", 5)) {
        node_lines_each(lines, text + 5);
        return;
    }
    if (lines->thing && !node_lines_if(lines, text)) {
        return;
    }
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
        if (lines->outer && line->graph != lines->outer->thing->graph) {
            node_lines_refuse(lines, "[%s] can't be in a [%s]", word, lines->outer->thing->word);
            return;
        }
        lines->thing = line;
        lines->graph = lines->last = on = line->begin(world, label);
        node_lines_seed_read(world, lines);
        if (lines->outer) {
            return;     // what the outer one is, it is
        }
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
    if (line->another) {
        node_lines_another(world, lines, on, line, word, label, inputs ? inputs : text + strlen(text));
        return;
    }
    node_lines_inputs(world, lines, on, line, word, label, inputs ? inputs : text + strlen(text));
}

static char* node_lines_whole(FILE* file) {
    size_t held = 4096, count = 0, got;
    char* text = malloc(held);
    while ((got = fread(text + count, 1, held - count - 1, file))) {
        count += got;
        if (count + 1 == held) {
            text = realloc(text, held *= 2);
        }
    }
    text[count] = 0;
    return text;
}

// lines' file read, a graph of its own or in place of an outer file's line: that one's first line is what it all is, and its last ends it.
//  0 if any line of it is wrong
static entity node_lines_load(ecs* world, NodeLines* lines, FILE* file) {
    char buffer[node_line_size];
    byte ended = 0;
    char* whole = node_lines_whole(file);
    lines->at = whole;
    while (*lines->at) {
        const size_t length = strcspn(lines->at, "\n");
        lines->number++;
        if (length > node_line_size - 2) {
            node_lines_refuse(lines, "a line is at most %i letters", node_line_size - 2);
            break;
        }
        snprintf(buffer, sizeof(buffer), "%.*s", (int) length, lines->at);
        lines->at += length + (lines->at[length] == '\n');
        char* text = node_lines_trim(buffer);
        if (text[0]) {
            ended = lines->thing && lines->thing->end && !strncmp(text, lines->thing->end, strcspn(lines->thing->end, " "));
            if (ended && lines->outer) {
                break;
            }
            node_lines_read(world, lines, text);
            if (!lines->thing) {
                break;      // it isn't known what the others can be
            }
        }
    }
    free(whole);
    if (lines->loops_count) {
        node_lines_refuse(lines, "an each has no next after it");
    }
    if (lines->thing && !lines->steps) {
        node_lines_refuse(lines, "it has no nodes, a line each after the first");
    } else if (lines->thing && lines->thing->end && !ended && !lines->outer) {
        snprintf(buffer, sizeof(buffer), "%s", lines->thing->end);
        node_lines_read(world, lines, buffer);
    }
    if (lines->errors && lines->graph) {
        zox_delete(lines->graph);
    }
    return lines->errors ? 0 : lines->graph;
}

// the graph of a file in the short form, 0 if any line of it is wrong, the first of them in wrong (load_nodegraph)
//  - words: "name=value"s for what's in it, as those of a line that runs it. One that nothing in it takes is wrong
entity load_nodegraph_lines_given(ecs* world, FILE* file, const char* path, const char* words, int* wrong) {
    char text[node_line_size];
    NodeLineGiven given[node_line_values];
    int count = 0;
    snprintf(text, sizeof(text), "%s", words);
    for (char* word = strtok(text, " "); word && count < node_line_values; word = strtok(NULL, " ")) {
        char* value = strchr(word, '=');
        if (value) {
            *value++ = 0;
        }
        given[count++] = (NodeLineGiven) { word, value ? value : "", 0 };
    }
    NodeLines lines = { .world = world, .path = path, .kinds = zox_each_collect(world, zox_id(NodeLine)), .given = given, .given_count = count };
    entity graph = node_lines_load(world, &lines, file);
    dispose_entity_array_d(lines.kinds);
    for (int i = 0; graph && i < count; i++) {
        if (!given[i].used && !node_lines_is_seed(&lines, given[i].name)) {
            node_lines_refuse(&lines, "nothing in it takes [%s=%s]", given[i].name, given[i].value);
        }
    }
    if (graph && lines.errors) {
        zox_delete(graph);
        graph = 0;
    }
    *wrong = lines.wrong;
    return graph;
}

entity load_nodegraph_lines(ecs* world, FILE* file, const char* path, int* wrong) {
    return load_nodegraph_lines_given(world, file, path, "", wrong);
}

// what's written of a graph's node

// the name a node's line has after its kind, 0 if it has none
static byte node_lines_name_of(ecs* world, entity node, char* text, int size) {
    const entity kind = node_kind(world, node);
    char word[32] = "";
    if (kind) {
        node_kind_word(world, kind, word, sizeof(word));
    }
    const char* name = zox_get(node, ZoxName)->value;
    const size_t length = strlen(word);
    const byte has = length && !strncmp(name, word, length) && name[length] == ' ';
    snprintf(text, size, "%s", has ? name + length + 1 : "");
    return has;
}

// pin's or on's value of input as text, 0 if it has none
static byte node_lines_text(ecs* world, const NodeLineInput* input, entity on, entity pin, const char labels[][32], char* text, int size) {
    const entity source = pin ? zox_get_link(world, pin, VariableLink) : 0;
    if (source && zox_has(source, NodeOutput)) {
        return node_lines_name_of(world, zox_get_parent(world, source), text, size);
    }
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
    } else if (input->type == tool_text) {
        const byte spaced = strchr(value, ' ') != NULL;
        snprintf(text, size, spaced ? "\"%s\"" : "%s", (const char*) value);
    } else {
        nodegraph_format_property(input->type, value, text, size);
        for (char* c = text; *c; c++) {
            *c = *c == ' ' ? ',' : *c;
        }
    }
    return 1;
}

// e's own value as a line has it, "" if it has none
static void node_lines_value_text(ecs* world, entity e, char* text, int size) {
    NodegraphProperty property;
    text[0] = 0;
    if (nodegraph_value_property(world, e, &property)) {
        nodegraph_format_property(property.type, zox_get_id(e, property.component), text, size);
    }
    for (char* c = text; *c; c++) {
        *c = *c == ' ' ? ',' : *c;
    }
}

// a pin's: what it's wired to, or its own
static void node_lines_pin_text(ecs* world, entity pin, char* text, int size) {
    const entity variable = zox_get_link(world, pin, VariableLink);
    if (variable) {
        snprintf(text, size, "%s", zox_get(variable, ZoxName)->value);
    } else {
        node_lines_value_text(world, pin, text, size);
    }
}

// all of on's pins of a role as they're written, commas between: what they're wired to or their values. 0 if it has none
static byte node_lines_pins_text(ecs* world, entity on, entity role, char* text, int size) {
    entity pins[node_variables_max];
    const uint count = zox_get_children_by_id(world, on, pins, node_variables_max, role);
    int length = 0;
    for (uint i = 0; i < count && length < size; i++) {
        char value[128];
        node_lines_pin_text(world, pins[i], value, sizeof(value));
        length += snprintf(text + length, size - length, "%s%s", length ? "," : "", value);
    }
    return length > 0 && length < size;
}

// a pin of node a line can't hold: one its kind doesn't name, wired but to a colour, wired to a node with no name, or a shape that isn't node's own; 0 if there's none
static entity node_lines_unheld(ecs* world, entity node, const NodeLine* line) {
    const byte numbers = !line->graph || node_line_wires(zox_get(*line->graph, NodeLine));
    entity unheld = 0;
    zox_each_child(world, node, zox_id(NodeInput), pin) {
        if (unheld || zox_get_link(world, pin, ValueLink) == node) {
            continue;
        }
        const NodeLineInput* held = NULL;
        if (line->another && zox_has(pin, PinValue)) {
            continue;
        }
        for (byte j = 0; j < line->count && !held; j++) {
            held = !(line->inputs[j].flags & node_line_output) && zox_has_id(pin, *line->inputs[j].at) ? &line->inputs[j] : NULL;
        }
        // a number on a wire is its name
        const byte wired = numbers && held && (held->type == tool_float || held->type == tool_float3);
        const entity source = zox_get_link(world, pin, VariableLink);
        char name[64];
        const byte unnamed = source && zox_has(source, NodeOutput) && !node_lines_name_of(world, zox_get_parent(world, source), name, sizeof(name));
        if (!held || unnamed || (source && !held->set && !held->carries && !wired)) {
            unheld = pin;
        }
    }
    return unheld;
}

// on's inputs that aren't their defaults, " name=value" each, its colours counted and called by label
static void node_lines_write_inputs(ecs* world, const NodeLine* line, entity on, char* label, int label_size, byte* colours, char labels[][32], char* text, int size) {
    const byte numbers = !line->graph || node_line_wires(zox_get(*line->graph, NodeLine));     // a wire is a number's, not a colour
    int length = 0, added = line->colours;
    text[0] = 0;
    for (byte i = 0; i < line->count; i++) {
        const NodeLineInput* input = &line->inputs[i];
        const byte many = input->carries || input->most, is_pin = !input->text && !many && !zox_id_size(*input->at);
        const entity pin = is_pin ? find_node_pin(world, on, zox_id(NodeInput), *input->at) : 0;
        char value[node_line_size];
        if (input->flags & node_line_output || (is_pin && !pin) || !(input->text ? input->text(world, on, value, sizeof(value)) :
            many ? node_lines_pins_text(world, on, *input->at, value, sizeof(value)) : node_lines_text(world, input, on, pin, labels, value, sizeof(value)))) {
            continue;
        }
        const entity variable = pin ? zox_get_link(world, pin, VariableLink) : 0;
        if (variable && !label[0] && !numbers) {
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

// what a node gives another file's values, after its own inputs
static void node_lines_write_values(ecs* world, entity node, char* text, int size) {
    entity pins[node_variables_max];
    const uint count = zox_get_children_by_id(world, node, pins, node_variables_max, zox_id(PinValue));
    int length = strlen(text);
    for (uint i = 0; i < count && length < size; i++) {
        char value[128];
        node_lines_pin_text(world, pins[i], value, sizeof(value));
        length += snprintf(text + length, size - length, " %s=%s", zox_get(pins[i], ZoxName)->value, value);
    }
}

// a graph's numbers that none of its nodes makes: values of its file that are wired
static void node_lines_write_named(ecs* world, FILE* file, entity graph, const entity* nodes, int nodes_count) {
    zox_each_child(world, graph, zox_id(NodeVariable), variable) {
        NodegraphProperty property;
        byte made = !nodegraph_value_property(world, variable, &property) || (property.type != tool_float && property.type != tool_float3);
        for (int j = 0; j < nodes_count && !made; j++) {
            const entity pin = find_node_pin(world, nodes[j], zox_id(NodeOutput), zox_id(PinOut));
            made = pin && zox_get_link(world, pin, VariableLink) == variable;
        }
        if (!made) {
            char value[128];
            node_lines_value_text(world, variable, value, sizeof(value));
            fprintf(file, "value %s=%s\n", zox_get(variable, ZoxName)->value, value);
        }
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
    if (line->another) {
        *colours = node_line_unknown;       // its file's, not counted here: numbers after it
        node_lines_write_values(world, node, text, sizeof(text));
    }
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
    if (node_line_wires(first)) {
        node_lines_write_named(world, file, graph, nodes, count);
    }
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
