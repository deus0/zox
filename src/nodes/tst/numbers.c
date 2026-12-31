// Numbers worked out in a graph and in its file (fun/numbers.c, io/sums.c), on the lines test's own kinds (tst/lines.c)
//  - node_sums: sums with brackets, functions and defaults are what they should be; those that can't be worked out are refused
//  - node_line_turns: lines read again for each of a count, one in another, none of them, and lines left out by if=
//  - node_numbers: a run of number nodes, each reading the ones before by their names, and written back the same
//  - run: bash bsh/tst.sh node_sums --module nodes
static entity node_numbers_test_last(ecs* world, entity graph, entity role) {
    entity nodes[node_stack_max];
    int count = 0;
    // its end is the one after it
    return graph && nodegraph_tool_chain(world, graph, nodes, &count) && count > 1 ? find_node_pin(world, nodes[count - 2], zox_id(NodeInput), role) : 0;
}

static void node_sums_check(ecs* world) {
    const struct { const char* sum; float is; } sums[] = {
        { "$a+1", 4 }, { "($a+1)*2", 8 }, { "-$a/2", -1.5f }, { "$a/0", 0 }, { "$a%2", 1 }, { "-1%$a", 2 }, { "$b", 0.5f }, { "$a-$a*$b", 1.5f },
        { "add($a,1)", 4 }, { "least($a,$b)", 0.5f }, { "most($a,$b)", 3 }, { "sin(90)", 1 }, { "cos($a*60)", -1 }, { "root($a*3)", 3 }, { "floor($a/2)", 1 }, { "round($a/2)", 2 },
        { "mix(0,$a)", 1.5f }, { "mix(0,$a,0.1)", 0.3f }, { "less($a,4)", 1 }, { "pick(less($a,2),1,7)", 7 }, { "pick($a,5)", 5 }, { "2*most(1,add(2,$a))", 0 }, { "$a*most(1,add(2,$a))", 15 },
    };
    char text[256];
    for (size_t i = 0; i < sizeof(sums) / sizeof(*sums); i++) {
        int wrong = 0;
        snprintf(text, sizeof(text), "thing sums\nvalue a=3 b=0.5\nmany in39=%s\n", sums[i].sum);
        const entity graph = node_lines_test_load(world, text, &wrong), pin = node_numbers_test_last(world, graph, zox_id(PinB));
        const byte refused = sums[i].sum[0] == '2';     // a part that begins with a number is one: a $ or a function has to be in it
        const float is = pin ? zox_getv(pin, FloatValue) : -1;
        zox_tst_check(refused ? pin && is == 10 : pin && fabsf(is - sums[i].is) < 0.0001f, "[%s] is [%f], not [%f]", sums[i].sum, is, refused ? 10 : sums[i].is);
        zox_delete_safe(graph);
    }
    const char* const wrongs[] = { "$c", "($a+1", "$a+", "add($a)", "add($a,1,2)", "$a+blob(1)", "vector($a)", "$a$b", "$a+1)" };
    for (size_t i = 0; i < sizeof(wrongs) / sizeof(*wrongs); i++) {
        int wrong = 0;
        snprintf(text, sizeof(text), "thing sums\nvalue a=3 b=0.5\nmany in39=%s\n", wrongs[i]);
        const entity graph = node_lines_test_load(world, text, &wrong);
        zox_tst_check(!graph && wrong == 3, "[%s] isn't refused at line 3 but [%i]", wrongs[i], wrong);
    }
    // the same by a seed, and between its two
    float was = -1;
    for (int i = 0; i < 20; i++) {
        int wrong = 0;
        snprintf(text, sizeof(text), "thing sums\nmany in39=random(%i,2,4)\n", i % 10);
        const entity graph = node_lines_test_load(world, text, &wrong), pin = node_numbers_test_last(world, graph, zox_id(PinB));
        const float is = pin ? zox_getv(pin, FloatValue) : -1;
        zox_tst_check(is >= 2 && is <= 4 && is != was && fabs(is - node_random(i % 10, 2, 4)) < 0.0001, "seed [%i] is [%f] after [%f]", i % 10, is, was);
        was = is;
        zox_delete_safe(graph);
    }
}

static int node_numbers_test_count(ecs* world, const char* text, int* wrong) {
    entity nodes[node_stack_max];
    int count = 0;
    const entity graph = node_lines_test_load(world, text, wrong);
    const byte there = graph && nodegraph_tool_chain(world, graph, nodes, &count);
    zox_delete_safe(graph);
    return there ? count - 1 : -1;
}

static void node_line_turns_check(ecs* world) {
    const struct { const char* text; int count, wrong; } files[] = {
        { "thing t\neach i=1,3\ntint\nnext\n", 3, 0 },
        { "thing t\neach i=1,3\neach j=1,$i\ntint\nnext\ntint\nnext\n", 9, 0 },
        { "thing t\ntint\neach i=1,0\neach j=1,3\ntint\nnext\nblob\nnext\ntint\n", 2, 0 },
        { "thing t\neach i=1,4\nvalue half=$i/2\ntint brightness=$half if=less($half,1.5)\nnext\ntint\n", 3, 0 },
        { "thing t\ntint if=0\ntint if=1\n", 1, 0 },
        { "thing t\neach i=1,3\nblob\nnext\n", -1, 3 },          // said once
        { "thing t\neach i=1,3\ntint\n", -1, 3 },                  // no next
        { "thing t\ntint\nnext\n", -1, 3 },                        // no each
        { "thing t\neach i=1\ntint\nnext\n", -1, 2 },
        { "thing t\neach i=1,2\neach i=1,2\ntint\nnext\nnext\n", -1, 3 },
        { "thing t\ntint if=blob\n", -1, 2 },
    };
    for (size_t i = 0; i < sizeof(files) / sizeof(*files); i++) {
        int wrong = 0;
        const int count = node_numbers_test_count(world, files[i].text, &wrong);
        zox_tst_check(count == files[i].count && wrong == files[i].wrong, "file [%i] has [%i] nodes, not [%i], and is wrong at [%i], not [%i]", (int) i, count, files[i].count, wrong, files[i].wrong);
    }
}

static void node_numbers_check(ecs* world) {
    static const char text[] = "thing sums\nnumber wide is=3\nadd more a=wide b=1\nmultiply twice a=more b=2\npick one is=wide then=twice otherwise=5\nvector all x=one y=0 z=wide\ntint brightness=one\n";
    int wrong = 0;
    const entity graph = node_lines_test_load(world, text, &wrong);
    zox_tst_check(graph && !wrong, "it isn't read, wrong line [%i]", wrong);
    if (!graph) {
        return;
    }
    zox_add(graph, GraphStack);
    const GraphStack* stack = graph_stack(world, graph);
    StackSlot slots[node_stack_variables] = { 0 };
    float bright = 0;
    for (int i = 0; i < stack->count; i++) {
        const StackRun run = { world, &stack->steps[i], slots, stack->variables_count, 0, stack };
        const byte number = node_number_step(&run, slots), tint = zox_has(run.step->node, LinesTintNode);
        const FloatValue* value = tint ? stack_input(&run, zox_id(PinA), zox_id(FloatValue)) : NULL;
        zox_tst_check(number == i < 5, "step [%i] is a number's [%i]", i, number);
        bright = value ? value->value : bright;
    }
    zox_tst_check(bright == 8, "a tint by (3+1)*2 is [%f] bright", bright);
    const byte all = graph_stack_variable(stack, find_node_variable(world, graph, "all"));
    zox_tst_check(all && slots[all - 1].set && float3_distance(slots[all - 1].value.f3, (float3) { 8, 0, 3 }) < 0.001f, "a vector isn't its three");
    const char* path = zox_tst_path("written.graph");
    char written[512] = "";
    zox_tst_check(save_nodegraph_lines(world, graph, zox_id(LinesTestGraph), "sums", path), "it isn't written");
    FILE* file = fopen(path, "r");
    if (file) {
        written[fread(written, 1, sizeof(written) - 1, file)] = 0;
        fclose(file);
    }
    static const char expected[] = "thing sums\nnumber wide is=3\nadd more a=wide b=1\nmultiply twice a=more b=2\npick one is=wide then=twice otherwise=5\nvector all x=one z=wide\ntint brightness=one\n";
    zox_tst_check(!strcmp(written, expected), "it's written as [%s]", written);
    zox_delete(graph);
}

static void zox_tsts_node_numbers(void) {
    const struct { const char* name; void (*check)(ecs*); } tests[] = { { "node_sums", node_sums_check }, { "node_line_turns", node_line_turns_check }, { "node_numbers", node_numbers_check } };
    for (byte i = 0; i < sizeof(tests) / sizeof(*tests); i++) {
        zox_tst_add(tests[i].name, zox_tst_node_prefabs_ready, tests[i].check, 10);
        zox_tst_set_setup(tests[i].name, NULL, 1);
    }
}
