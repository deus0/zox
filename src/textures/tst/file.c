// tst: texture_file, a texture written by hand is drawn as its lines say, each frame of its flows too (io/lines.c, ins/group.c)
//  - its flows are in a group by name, with their frames and stride; a part's wave moves it by where its frame is in the flow
//  - the same graph and seed again is the same group; a wrong line and the file is refused, by its number
static entity texture_file_load(ecs* world, const char* last, int* wrong) {
    const char* path = zox_tst_path("texture.graph");
    FILE* file = fopen(path, "w+");
    if (!file) {
        return 0;
    }
    fprintf(file, "texture file_tst size=16\n"
        "swatch red color=200,0,0\n"
        "flow still frames=1\n"
        "flow lift frames=4 stride=2\n"
        "wave high amount=4 start=0.25\n"
        "%s\n", last);
    rewind(file);
    const entity graph = load_nodegraph_lines(world, file, path, wrong);
    fclose(file);
    return graph;
}

// the lowest row with red in it as frame is drawn, -1 for none
static int texture_file_lowest(ecs* world, entity frame, entity graph) {
    TextureData data = { 0 };
    texture_stack_run(world, frame, graph, &data, int2_single(16));
    int lowest = -1;
    for (int i = data.length - 1; i >= 0; i--) {
        lowest = color_equal(data.value[i], (color) { 200, 0, 0, 255 }) ? i / 16 : lowest;
    }
    dispose_TextureData(&data);
    return lowest;
}

static void zox_tst_texture_file_check(ecs* world) {
    int wrong = 0;
    const entity graph = texture_file_load(world, "box color=red position=6,6 size=4,4 up=high", &wrong);
    zox_tst_check(graph, "the file isn't loaded, line [%i] is wrong", wrong);
    if (!graph) {
        return;
    }
    const entity owner = zox_new(), group = spawn_texture_group(world, owner, graph, 1);
    const entity still = find_flow(world, group, "still"), lift = find_flow(world, group, "lift");
    zox_tst_check(still && lift, "a flow isn't in the group by its name");
    if (still && lift) {
        const AnimationLinks* frames = zox_get(lift, AnimationLinks);
        zox_tst_check(frames->length == 4 && zox_getv(lift, FlowStride) == 2, "it has [%i] frames", frames->length);
        const struct { const char* name; entity frame; int lowest; } wants[] = { { "still", zox_get(still, AnimationLinks)->value[0], 6 },
            { "a turn's start", frames->value[0], 10 }, { "half through it", frames->value[2], 2 } };
        for (int i = 0; i < 3; i++) {
            const int lowest = texture_file_lowest(world, wants[i].frame, graph);
            zox_tst_check(lowest == wants[i].lowest, "[%s] the box is at [%i], not [%i]", wants[i].name, lowest, wants[i].lowest);
        }
    }
    zox_tst_check(spawn_texture_group(world, owner, graph, 1) == group, "the same look again is another group");
    zox_tst_check(!texture_file_load(world, "box color=red position=12,12 wide=8", &wrong) && wrong == 6, "a wrong line [%i] isn't refused", wrong);
    zox_delete(owner);
    zox_delete(graph);
}

// tst: texture_joints, a joint on another is that far from it, and a curve is drawn through both as wide as it's told (sys/curve.c)
//  - at a flow's start and half through it, where the first joint's other key pose takes both
static void zox_tst_texture_joints_check(ecs* world) {
    int wrong = 0;
    const entity graph = texture_file_load(world, "joint low at=4,4,4,10\njoint ahead of=low at=7,0\n"
        "curve through=low,ahead color=red width=4 shade=0", &wrong);
    zox_tst_check(graph, "the file isn't loaded, line [%i] is wrong", wrong);
    if (!graph) {
        return;
    }
    const entity owner = zox_new(), lift = find_flow(world, spawn_texture_group(world, owner, graph, 1), "lift");
    const entity* frames = zox_get(lift, AnimationLinks)->value;
    const struct { entity frame; int4 sides; } wants[] = { { frames[0], { 2, 2, 12, 5 } }, { frames[2], { 2, 8, 12, 11 } } };
    for (int i = 0; i < 2; i++) {
        TextureData data = { 0 };
        texture_stack_run(world, wants[i].frame, graph, &data, int2_single(16));
        int4 is = { 16, 16, -1, -1 };
        for (int p = 0; p < data.length; p++) {
            if (color_equal(data.value[p], (color) { 200, 0, 0, 255 })) {
                is = (int4) { int_min(is.x, p % 16), int_min(is.y, p / 16), int_max(is.z, p % 16), int_max(is.w, p / 16) };
            }
        }
        dispose_TextureData(&data);
        const int4 want = wants[i].sides;
        zox_tst_check(is.x == want.x && is.y == want.y && is.z == want.z && is.w == want.w,
            "[%i] the curve is from [%i %i] to [%i %i], not [%i %i] to [%i %i]", i, is.x, is.y, is.z, is.w, want.x, want.y, want.z, want.w);
    }
    zox_delete(owner);
    zox_delete(graph);
}

// tst: texture_pick, a colour picked unlike another is never one like it, whatever the seed, unless there's no other, and one like it is always the nearest (sys/values.c)
static void zox_tst_texture_pick_check(ecs* world) {
    int wrong = 0;
    const entity graph = texture_file_load(world, "swatch near color=180,20,10\nswatch blue color=0,0,200\nswatch dim color=80,20,10\n"
        "pick worn from=near,blue unlike=red\npick only from=near unlike=red\npick warm from=blue,near like=dim lean=0.5\n"
        "box color=worn position=0,0 size=8,16\nbox color=only position=8,8 size=8,8\nbox color=warm position=8,0 size=8,8", &wrong);
    zox_tst_check(graph, "the file isn't loaded, line [%i] is wrong", wrong);
    if (!graph) {
        return;
    }
    const entity owner = zox_new();
    int alike = 0, others = 0, far = 0;
    for (lint seed = 1; seed <= 8; seed++) {
        const entity frame = zox_get(find_flow(world, spawn_texture_group(world, owner, graph, seed), "still"), AnimationLinks)->value[0];
        TextureData data = { 0 };
        texture_stack_run(world, frame, graph, &data, int2_single(16));
        alike += !color_equal(data.value[8 * 16 + 4], (color) { 0, 0, 200, 255 });
        others += !color_equal(data.value[12 * 16 + 12], (color) { 180, 20, 10, 255 });
        far += !color_equal(data.value[4 * 16 + 12], (color) { 130, 20, 10, 255 });
        dispose_TextureData(&data);
    }
    zox_tst_check(!alike, "[%i] of 8 seeds picked one like it", alike);
    zox_tst_check(!others, "[%i] of 8 seeds didn't pick the only one there is", others);
    zox_tst_check(!far, "[%i] of 8 seeds didn't pick the nearest, half way to it", far);
    zox_delete(owner);
    zox_delete(graph);
}

// tst: texture_sub_graph, a graph in another ("graph <name>", sys/sub.c, nodes' fun/sub.c) is drawn where it's told, as large, in the colour it's
//  given, over or behind; by its own swatch if it's given none. One in itself is left out, it doesn't go round for good
static entity texture_sub_load(ecs* world, const char* lines) {
    int wrong = 0;
    const char* path = zox_tst_path("texture_sub.graph");
    FILE* file = fopen(path, "w+");
    if (!file) {
        return 0;
    }
    fputs(lines, file);
    rewind(file);
    const entity graph = load_nodegraph_lines(world, file, path, &wrong);
    fclose(file);
    zox_tst_check(graph, "the file isn't loaded, line [%i] is wrong", wrong);
    return graph;
}

static void zox_tst_texture_sub_graph_check(ecs* world) {
    const color red = { 200, 0, 0, 255 }, blue = { 0, 0, 200, 255 }, green = { 0, 200, 0, 255 };
    const entity part = texture_sub_load(world, "texture sub_tst_part size=8\nswatch color color=200,0,0\nbox color=color position=0,0 size=4,4\n");
    const entity whole = texture_sub_load(world, "texture sub_tst_whole size=16\nswatch sea color=0,0,200\nbox color=0,200,0 position=8,8 size=2,2\n"
        "graph sub_tst_part\ngraph sub_tst_part color=sea offset=8,0 scale=2\ngraph sub_tst_part offset=8,8 over=0\n");
    const entity round = texture_sub_load(world, "texture sub_tst_round size=16\nbox color=200,0,0 position=0,0 size=4,4\ngraph sub_tst_round offset=8,8\n");
    if (!part || !whole || !round) {
        return;
    }
    const entity frame = zox_new();
    zox_link(world, frame, NodeGraphLink, whole);
    TextureData data = { 0 };
    texture_stack_run(world, frame, whole, &data, int2_single(16));
    const struct { const char* name; int x, y; color is; } wants[] = { { "in its own colour", 1, 1, red }, { "past it", 5, 1, color_clear },
        { "given a colour", 9, 1, blue }, { "twice as large", 15, 7, blue }, { "behind what's drawn", 9, 9, green }, { "seen past it", 11, 11, red } };
    for (int i = 0; i < 6; i++) {
        const color c = data.value[wants[i].y * 16 + wants[i].x];
        zox_tst_check(color_equal(c, wants[i].is), "[%s] it's [%i %i %i %i]", wants[i].name, c.r, c.g, c.b, c.a);
    }
    zox_link(world, frame, NodeGraphLink, round);
    texture_stack_run(world, frame, round, &data, int2_single(16));
    zox_tst_check(color_equal(data.value[17], red) && !data.value[9 * 16 + 9].a, "one in itself is drawn in itself");
    dispose_TextureData(&data);
    zox_delete(frame);
    zox_delete(part);
    zox_delete(whole);
    zox_delete(round);
}
