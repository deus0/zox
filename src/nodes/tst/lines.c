// A graph's file written by hand (io/lines.c), its kinds the test's own: a graph of a colour, boxes in it and an end
//  - node_lines_read: comments, a label, a pin, a component, a default and the end added are what the file says
//  - node_lines_refused: a file with one wrong line isn't loaded, and its number is known
//  - node_lines_written: a graph written comes back the same, and what's a default isn't written
//  - node_lines_many: a node of 40 inputs reads its last one, and the rest are their default (past 32 it was "written twice")
//  - run: bash bsh/tst.sh node_lines_read --module nodes
zox_tag(LinesTestGraph);
zox_tag(LinesTintNode);
zox_tag(LinesBoxNode);
zox_tag(LinesEndNode);
zox_tag(LinesManyNode);
zoxc_byte3(LinesTestPlace);

static const char* const node_lines_test_words[] = { "flat", "shiny", NULL };
static const NodeLineInput node_lines_test_tint[] = { { "brightness", &zox_id(PinA), tool_float, "1" },
    { "look", &zox_id(PinB), tool_byte, "flat", 0, node_lines_test_words }, { "called", &zox_id(PinCalled), tool_text } };
static const NodeLineInput node_lines_test_box[] = { { "voxel", &zox_id(PinA), tool_byte, NULL, node_line_needed | node_line_shade },
    { "place", &zox_id(LinesTestPlace), tool_byte3, NULL, node_line_needed } };
static const NodeLineInput node_lines_test_end[] = { { "whole", &zox_id(PinA), tool_byte, "0" } };

#define node_lines_test_many 40
static char node_lines_test_many_names[node_lines_test_many][8];
static NodeLineInput node_lines_test_many_inputs[node_lines_test_many];

static entity node_lines_test_graph(ecs* world, const char* name) {
    return spawn_nodegraph(world, 0, name);
}

static entity node_lines_test_node(ecs* world, entity kind) {
    zox_instance(prefab_node);
    char word[32];
    node_kind_word(world, kind, word, sizeof(word));
    zox_add_id(e, kind);
    set_ZoxName(world, e, word);
    return e;
}

static void node_lines_test_kinds(ecs* world) {
    zoxd_tag(LinesTestGraph);
    zoxd_tag(LinesTintNode);
    zoxd_tag(LinesBoxNode);
    zoxd_tag(LinesEndNode);
    zoxd_tag(LinesManyNode);
    zoxd_byte3(LinesTestPlace);
    zox_set(zox_id(LinesTestGraph), NodeLine, { &zox_id(LinesTestGraph), .word = "thing", .begin = node_lines_test_graph, .node = node_lines_test_node, .end = "end whole=1", .numbers = 1 });
    zox_set(zox_id(LinesTintNode), NodeLine, { &zox_id(LinesTestGraph), node_lines_test_tint, 3, 1 });
    zox_set(zox_id(LinesBoxNode), NodeLine, { &zox_id(LinesTestGraph), node_lines_test_box, 2 });
    zox_set(zox_id(LinesEndNode), NodeLine, { &zox_id(LinesTestGraph), node_lines_test_end, 1 });
    // its last has a pin of its own, to be found by
    for (byte i = 0; i < node_lines_test_many; i++) {
        snprintf(node_lines_test_many_names[i], sizeof(node_lines_test_many_names[i]), "in%i", i);
        node_lines_test_many_inputs[i] = (NodeLineInput) { node_lines_test_many_names[i], i == node_lines_test_many - 1 ? &zox_id(PinB) : &zox_id(PinA), tool_float, "1" };
    }
    zox_set(zox_id(LinesManyNode), NodeLine, { &zox_id(LinesTestGraph), node_lines_test_many_inputs, node_lines_test_many });
}

static entity node_lines_test_load(ecs* world, const char* text, int* wrong) {
    const char* path = zox_tst_path("lines.graph");
    FILE* file = fopen(path, "w+");
    if (!file) {
        return 0;
    }
    fputs(text, file);
    rewind(file);
    const entity graph = nodegraph_is_lines(file) ? load_nodegraph_lines(world, file, path, wrong) : 0;
    fclose(file);
    return graph;
}

static const char node_lines_test_text[] =
    "# a thing\n"
    "thing red box\n"
    "\n"
    "tint red brightness=0.5   # its colour\n"
    "tint called=\"a stool legs=4\" look=shiny\n"
    "box voxel=red place=1,2,3\n"
    "box voxel=0 place=4,5,6\n";

static void node_lines_read_check(ecs* world) {
    int wrong = -1;
    const entity graph = node_lines_test_load(world, node_lines_test_text, &wrong);
    entity nodes[node_stack_max];
    int count = 0;
    zox_tst_check(graph && !wrong && nodegraph_tool_chain(world, graph, nodes, &count) && count == 5, "[%i] nodes, not its 4 and the end, wrong line [%i]", count, wrong);
    if (count != 5) {
        return;
    }
    const entity pins[] = { find_node_pin(world, nodes[0], zox_id(NodeInput), zox_id(PinA)), find_node_pin(world, nodes[1], zox_id(NodeInput), zox_id(PinA)),
        find_node_pin(world, nodes[2], zox_id(NodeInput), zox_id(PinA)), find_node_pin(world, nodes[4], zox_id(NodeInput), zox_id(PinA)) };
    if (!pins[0] || !pins[1] || !pins[2] || !pins[3]) {
        zox_tst_check(0, "a node has no pin for its input");
        return;
    }
    zox_tst_check(!strcmp(zox_getv(graph, ZoxName), "red box") && zox_has(graph, LinesTestGraph), "the graph isn't a thing called red box");
    zox_tst_check(zox_has(nodes[0], LinesTintNode) && zox_getv(pins[0], FloatValue) == 0.5f && zox_getv(pins[1], FloatValue) == 1, "the tints aren't 0.5 and their default");
    zox_tst_check(!strcmp(node_pin_text(world, nodes[1], zox_id(PinCalled)), "a stool legs=4"), "the words in quotes aren't one text");
    zox_tst_check(zox_has(nodes[2], LinesBoxNode) && zox_getv(pins[2], ByteValue) == 1 && byte3_equals(zox_getv(nodes[2], LinesTestPlace), (byte3) { 1, 2, 3 }),
        "the box isn't red's at 1,2,3");
    zox_tst_check(zox_has(nodes[4], LinesEndNode) && zox_getv(pins[3], ByteValue) == 1, "the last isn't a whole end");
    zox_delete(graph);
}

static void node_lines_refused_check(ecs* world) {
    const struct { const char* text; int wrong; } files[] = {
        { "box voxel=0 place=1,2,3\n", 1 },                                         // not what a file is
        { "thing\n", 1 },                                                           // no name
        { "thing a\nblob voxel=0\n", 2 },                                           // no such node
        { "thing a\n# here\nbox voxel=0 place=1,2,3 round=1\n", 3 },                // no such input
        { "thing a\nbox voxel=0\n", 2 },                                            // an input missing
        { "thing a\nbox voxel=blue place=1,2,3\n", 2 },                             // a colour there isn't
        { "thing a\ntint red\ntint red\n", 3 },                                     // two of a label
        { "thing a\ntint look=dull\n", 2 },                                         // not one of its words
        { "thing a\nbox voxel=0 place=1,2\nbox voxel=0 place=1,2,300\n", 2 },       // too few, and one too big
        { "thing a\nbox voxel=0 voxel=0 place=1,2,3\n", 2 },                        // twice
        { "thing a\n", 1 },                                                         // no nodes
    };
    for (size_t i = 0; i < sizeof(files) / sizeof(*files); i++) {
        int wrong = 0;
        const entity graph = node_lines_test_load(world, files[i].text, &wrong);
        zox_tst_check(!graph && wrong == files[i].wrong, "file [%i] is wrong at line [%i], not [%i]%s", (int) i, files[i].wrong, wrong, graph ? " and loaded" : "");
    }
}

static void node_lines_written_check(ecs* world) {
    static const char expected[] = "thing red box\ntint red brightness=0.5\ntint look=shiny called=\"a stool legs=4\"\nbox voxel=red place=1,2,3\nbox voxel=0 place=4,5,6\n";
    int wrong;
    const entity graph = node_lines_test_load(world, node_lines_test_text, &wrong);
    const char* path = zox_tst_path("written.graph");
    zox_tst_check(graph && save_nodegraph_lines(world, graph, zox_id(LinesTestGraph), "red box", path), "it wasn't written");
    char text[512] = "";
    FILE* file = fopen(path, "r");
    if (file) {
        text[fread(text, 1, sizeof(text) - 1, file)] = 0;
        fclose(file);
    }
    zox_tst_check(!strcmp(text, expected), "it's written as [%s]", text);
    zox_delete_safe(graph);
}

static void node_lines_many_check(ecs* world) {
    int wrong = -1;
    const entity graph = node_lines_test_load(world, "thing wide\nmany in39=7\n", &wrong);
    entity nodes[node_stack_max];
    int count = 0;
    const byte there = graph && nodegraph_tool_chain(world, graph, nodes, &count) && count == 2;
    zox_tst_check(there && !wrong, "it isn't read, wrong line [%i]", wrong);
    if (there) {
        const entity first = find_node_pin(world, nodes[0], zox_id(NodeInput), zox_id(PinA)), last = find_node_pin(world, nodes[0], zox_id(NodeInput), zox_id(PinB));
        zox_tst_check(first && zox_getv(first, FloatValue) == 1 && last && zox_getv(last, FloatValue) == 7, "its last isn't the 7 that's written, or its first not its default");
        zox_delete(graph);
    }
}

static void zox_tsts_node_lines(ecs* world) {
    node_lines_test_kinds(world);
    const struct { const char* name; void (*check)(ecs*); } tests[] = { { "node_lines_read", node_lines_read_check },
        { "node_lines_refused", node_lines_refused_check }, { "node_lines_written", node_lines_written_check },
        { "node_lines_many", node_lines_many_check } };
    for (byte i = 0; i < sizeof(tests) / sizeof(*tests); i++) {
        zox_tst_add(tests[i].name, zox_tst_node_prefabs_ready, tests[i].check, 10);
        zox_tst_set_setup(tests[i].name, NULL, 1);
        zox_tst_set_manual(tests[i].name);
    }
}
