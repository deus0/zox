// A thing's own seed: crate seed=5, or the line of another file that runs this one. All that's drawn from it is by the name of what it's for, each its own stream
//  (seed_of): a line added, taken out or moved changes none of the others'
//  - roll name=is,low,high: a value from low to high, or with a fourth number in steps of that from low (1: whole). roll name=this|that|that: one of them
//  - with no seed it's the first of them, as it was designed; given by who builds it, it's that
//  - an input that is a seed (node_line_seeded) is mixed with it
// what the file's given for it, on its graph too for what's picked as it runs (Seed)
static void node_lines_seed_read(ecs* world, NodeLines* lines) {
    for (int i = 0; i < lines->given_count; i++) {
        const NodeLineGiven* given = &lines->given[i];
        lines->seed = node_lines_is_seed(lines, given->name) && !given->type ? atoi(given->value) : lines->seed;
    }
    if (lines->seed) {
        zox_setv(lines->graph, Seed, lines->seed);
    }
}

// the stream of something in this file by its name, and by the turn of each each it's in
static uint node_lines_stream(const NodeLines* lines, const char* name) {
    const char* file = lines->path;     // its name alone: the same on any machine
    for (const char* c = file; *c; c++) {
        file = *c == '/' || *c == '\\' ? c + 1 : file;
    }
    char key[node_line_size];
    uint turn = 0;
    for (int i = 0; i < lines->loops_count; i++) {
        turn = turn * 511 + lines->loops[i].now + 1;
    }
    snprintf(key, sizeof(key), "%s %s", file, name);
    return (uint) seed_of(lines->seed, key, turn);
}

// text, a roll's, to what it came to: 0 if it's none
static byte node_lines_rolled(const NodeLines* lines, const char* name, char* text, int size) {
    const uint roll = node_lines_stream(lines, name);
    int count = 1;
    for (const char* c = text; *c; c++) {
        count += *c == '|';
    }
    if (count > 1) {
        const char* at = text;
        for (int i = lines->seed ? roll % count : 0; i > 0; i--) {
            at = strchr(at, '|') + 1;
        }
        const size_t length = strcspn(at, "|");
        memmove(text, at, length);
        text[length] = 0;
        return length > 0;
    }
    double in[4] = { 0 };           // is, low, high, step
    const byte steps = nodegraph_parse_values(text, in, 4, -FLT_MAX, FLT_MAX, 0);
    if ((!steps && !nodegraph_parse_values(text, in, 3, -FLT_MAX, FLT_MAX, 0)) || in[1] > in[2] || (steps && in[3] <= 0)) {
        return 0;
    }
    const double part = roll % 100001 / 100001.0;
    const double is = !lines->seed ? in[0] : steps ? in[1] + in[3] * floor(part * (floor((in[2] - in[1]) / in[3] + 0.001) + 1)) : in[1] + (in[2] - in[1]) * part;
    snprintf(text, size, "%g", fabs(is) < 1e-9 ? 0 : is);
    return 1;
}

// what's written for a seed of a line, as its thing's own seed has it: by its kind, what it makes or works on and which number's written
static const char* node_lines_seeded(const NodeLines* lines, const NodeLine* line, const char* kind, const char* label, const char* const* values, const char* written, char* text, int size) {
    if (!lines->seed) {
        return written;
    }
    char name[256];
    const char* of = "";
    for (byte i = 0; i < line->count; i++) {
        of = values[i] && line->inputs[i].at == &zox_id(PinIn) ? values[i] : of;
    }
    snprintf(name, sizeof(name), "%s %s %s %i", kind, label, of, written ? atoi(written) : 1);
    snprintf(text, size, "%i", (int) (node_lines_stream(lines, name) % 1000000));
    return text;
}
