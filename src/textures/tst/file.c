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
