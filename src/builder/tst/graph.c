// tst: builds by graphs, as their files have them
//  - builder_kinds: every kind of node has a step, a line and typed pins; what doesn't fit isn't wired, in code or a file
//  - builder_graph: a wall made, cut, coloured, textured and placed: its pieces, sections, places, what's solid; an array, an instance, a parent, the world's space
//  - builder_code: a build made in code, no file nor editor
//  - builder_files: a build of two of another file's, each moved by its line
//  - run: bash bsh/tst.sh builder_graph --module builder
static entity builder_tst_load(ecs* world, const char* text, int* wrong) {
    const char* path = zox_tst_path("build.graph");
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

static byte builder_tst_rewrite(const char* name, const char* text) {
    FILE* file = fopen(zox_tst_path(name), "w");
    if (!file) {
        return 0;
    }
    fputs(text, file);
    fclose(file);
    return 1;
}

// a file read as a game's are, there after
byte builder_tst_file(ecs* world, const char* name, const char* text) {
    return builder_tst_rewrite(name, text) && load_nodegraph(world, 0, zox_tst_path(name)) != 0;
}

static void builder_kinds_check(ecs* world) {
    entity_array_d* kinds = zox_each_collect(world, zox_id(BuilderKind));
    for (size_t i = 0; i < kinds->size; i++) {
        zox_tst_check(zox_has(kinds->data[i], NodeLine) && zox_get(kinds->data[i], BuilderKind)->step, "[%s] has no line or step", zox_get_name(kinds->data[i]));
    }
    dispose_entity_array_d(kinds);
    const struct { const char* text; int wrong; } files[] = {
        { "build a\nbox\n", 2 },                                            // no name for what it makes
        { "build a\nbox b\nextrude of=c distance=1\n", 3 },                 // nothing's called that
        { "build a\nbox b\nspawn mesh of=b\n", 3 },                         // a geometry isn't a mesh yet
        { "build a\nmaterial m\nextrude of=m\n", 3 },                       // nor a material a geometry
        { "build a\nbox b\napply material of=b material=b\n", 3 },          // nor a geometry a material
        { "build a\nbox b\ngenerate mesh b of=b\n", 3 },                    // one name, two types
        { "build a\nbox b\ngenerate mesh m of=b\nparent of=m to=m\n", 4 },  // a mesh isn't placed
        { "build a\npolygon p points=0,0,1\n", 2 },                         // half a corner
        { "build a\nbox b\nextrude of=b faces=up\n", 3 },                   // not one of its words
        { "build a\nvalue w=2\nbox b size=$w,1,$h\n", 3 },                 // no value's called that
        { "build a\nvalue w=2 w=3\nbox b\n", 2 },                          // named twice
        { "build a\nvalue w=2\nbox b size=$w,($w+1,1\n", 3 },              // a bracket left open
    };
    for (size_t i = 0; i < sizeof(files) / sizeof(*files); i++) {
        int wrong = 0;
        const entity graph = builder_tst_load(world, files[i].text, &wrong);
        zox_tst_check(!graph && wrong == files[i].wrong, "file [%i] is wrong at line [%i], not [%i]%s", (int) i, files[i].wrong, wrong, graph ? " and loaded" : "");
    }
    // written, it's what was read
    static const char text[] = "build w\nbox wall size=4,3,0.2\ncut of=wall at=0,0,0 size=1,2,1\nmaterial blue color=40,80,200\n"
        "apply material of=wall faces=sides below=1 material=blue\npolygon floor points=0,0,4,0,4,3\ncombine all of=wall,floor\ngenerate mesh whole of=all\nspawn mesh of=whole at=1,0,2\n";
    int wrong = 0;
    const entity graph = builder_tst_load(world, text, &wrong);
    const char* path = zox_tst_path("written.graph");
    zox_tst_check(graph && save_nodegraph_lines(world, graph, zox_id(BuilderGraph), "w", path), "it wasn't written, wrong line [%i]", wrong);
    char written[1024] = "";
    FILE* file = fopen(path, "r");
    if (file) {
        written[fread(written, 1, sizeof(written) - 1, file)] = 0;
        fclose(file);
    }
    zox_tst_check(!strcmp(written, text), "it's written as [%s]", written);
}

static const char builder_tst_text[] =
    "build tst wall\n"
    "box wall size=4,3,0.2\n"
    "cut of=wall size=1,2,1\n"
    "slice of=wall faces=sides at=0,1,0\n"
    "material blue color=40,80,200\n"
    "apply material of=wall faces=sides below=1 material=blue\n"
    "recalculate normals of=wall angle=0\n"
    "generate mesh whole of=wall\n"
    "place there at=0,0,5 turn=0,90,0\n"
    "spawn mesh first of=whole by=there\n"
    "instance mesh second of=first at=0,0,8\n"
    "box post size=0.2,1,0.2\n"
    "generate mesh post one of=post\n";

static int builder_tst_count(ecs* world, entity parent, entity tag) {
    entity children[64];
    return zox_get_children_by_id(world, parent, children, 64, tag);
}

// a build of a graph there is, run by hand
static entity builder_tst_build(ecs* world, entity graph, float3 position, int* errors) {
    zox_add(graph, GraphStack);
    const entity build = zox_new();
    set_ZoxName(world, build, "tst");
    const char* missing = "";
    builder_graph_ready(world, graph, &missing);
    *errors = spawn_builder_graph_pieces(world, build, graph, position, builder_rotation((float3) { 0, 90, 0 }), 0, 0);
    return build;
}

static void builder_graph_check(ecs* world) {
    char text[2048];
    // names are one word: the post's mesh is renamed
    snprintf(text, sizeof(text), "%.*s%s", (int) (strstr(builder_tst_text, "generate mesh post one") - builder_tst_text), builder_tst_text,
        "generate mesh posts of=post\narray row of=posts count=3,1,2 spacing=2,0,3 at=1,0,0\nset transform of=second at=0,1,8\nparent of=second to=first\n"
        "spawn mesh fixed of=posts at=7,0,7 space=world solid=no\n");
    int wrong = 0, errors = 0;
    const entity graph = builder_tst_load(world, text, &wrong);
    zox_tst_check(graph, "its file is wrong at line [%i]", wrong);
    if (!graph) {
        return;
    }
    const float3 at = { 100, 0, 0 };
    const entity build = builder_tst_build(world, graph, at, &errors);
    zox_tst_check(!errors, "[%i] of its nodes went wrong", errors);
    entity pieces[16];
    const int count = zox_get_children_by_id(world, build, pieces, 16, zox_id(BuilderPiece));
    zox_tst_check(count == 3, "it has [%i] pieces, not the first, the row and the fixed one: the second is in the first", count);
    for (int i = 0; i < count; i++) {
        const entity e = pieces[i];
        const char* name = zox_get(e, ZoxName)->value;
        const float3 position = zox_getv(e, Position3D);
        if (strstr(name, "first")) {
            const float4 turn = builder_rotation((float3) { 0, 90, 0 });
            const float3 expected = float3_add(at, float4_rotate_float3(turn, (float3) { 0, 0, 5 }));
            zox_tst_check(float3_distance(position, expected) < 0.01f, "the first is at [%f %f %f]", position.x, position.y, position.z);
            zox_tst_check(builder_tst_count(world, e, zox_id(BuilderSection)) == 2, "it isn't of 2 materials");
            zox_tst_check(builder_tst_count(world, e, zox_id(SolidBox)) == 3, "what's solid isn't the 3 boxes round its doorway");
            entity second[2];
            const int in = zox_get_children_by_id(world, e, second, 2, zox_id(BuilderPiece));
            const float3 kept = float3_add(at, float4_rotate_float3(turn, (float3) { 0, 1, 8 }));
            zox_tst_check(in == 1 && float3_distance(zox_getv(second[0], Position3D), kept) < 0.01f, "the second isn't in the first, where it was");
        } else if (strstr(name, "row")) {
            zox_tst_check(builder_tst_count(world, e, zox_id(BuilderPiece)) == 6, "an array of 3 by 2 isn't 6");
        } else {
            zox_tst_check(float3_distance(position, (float3) { 7, 0, 7 }) < 0.01f && !builder_tst_count(world, e, zox_id(SolidBox)),
                "the fixed one is at [%f %f %f] in the world, or solid", position.x, position.y, position.z);
        }
    }
    zox_delete(build);
    // a wrong name of a mesh or texture is an error, not a crash; a cube there is is one
    const entity lost = builder_tst_load(world, "build lost\nmesh a from=nothing\nmesh b from=cube\ngenerate mesh c of=b\nspawn mesh of=c\n", &wrong);
    const entity other = builder_tst_build(world, lost, float3_zero, &errors);
    zox_tst_check(errors == 1, "[%i] errors for one mesh there isn't", errors);
    zox_delete(other);
    builder_geometry g = { 0 };
    builder_geometry_of(&g, cube2_vertices, cube2_uvs, cube2_vertices_length, cube2_indicies, cube2_indicies_length);
    builder_tst_is(builder_tst_volume(&g), 1, "the engine's cube, its faces looking out as ours do");
    builder_tst_closed(&g, "the engine's cube");
    builder_geometry_free(&g);
}

static entity builder_tst_node(ecs* world, entity last, entity kind) {
    const entity e = spawn_builder_node(world, kind);
    if (zox_has(last, NodeGraph)) {
        zox_set_parent(world, e, last);
        zox_link(world, last, NodeLink, e);
    } else {
        new_link_single_node(world, last, e);
    }
    return e;
}

static void builder_code_check(ecs* world) {
    const entity graph = spawn_builder_graph(world, "tst code");
    const entity box = spawn_builder_variable(world, graph, "box", zox_id(GeometryValue)), mesh = spawn_builder_variable(world, graph, "mesh", zox_id(MeshValue));
    const entity shape = builder_tst_node(world, graph, zox_id(BuilderBoxNode)), up = builder_tst_node(world, shape, zox_id(BuilderExtrudeNode));
    const entity made = builder_tst_node(world, up, zox_id(BuilderGenerateMeshNode)), put = builder_tst_node(world, made, zox_id(BuilderSpawnMeshNode));
    const entity distance = spawn_node_input(world, up, zox_id(PinAmount), 0, 0);
    zox_setv(distance, FloatValue, 2);
    const byte wired = node_wire(world, box, shape, zox_id(PinOut)) && node_wire(world, box, up, zox_id(PinIn)) && node_wire(world, box, up, zox_id(PinOut)) &&
        node_wire(world, box, made, zox_id(PinIn)) && node_wire(world, mesh, made, zox_id(PinOut)) && node_wire(world, mesh, put, zox_id(PinIn));
    zox_tst_check(wired, "what fits wasn't wired");
    zox_tst_check(!node_connects(world, box, put, zox_id(PinIn)) && !node_connects(world, mesh, up, zox_id(PinIn)) && !node_connects(world, box, shape, zox_id(PinIn)),
        "what doesn't fit would be wired");
    int errors = 0;
    const entity build = builder_tst_build(world, graph, float3_zero, &errors);
    zox_tst_check(!errors && builder_tst_count(world, build, zox_id(BuilderPiece)) == 1, "it isn't built, [%i] errors", errors);
    zox_delete(build);
}

static void builder_files_check(ecs* world) {
    const byte bay = builder_tst_file(world, "tst_bay.graph", "build tst_bay\norigin at=0,0,0\nbox post size=0.2,1,0.2\ngenerate mesh posts of=post\nspawn mesh of=posts at=1,0,0\n");
    const byte row = builder_tst_file(world, "tst_row.graph", "build tst_row\ngraph file=tst_bay\ngraph file=tst_bay at=5,0,0\n");
    zox_tst_check(bay && row, "a file isn't read");
    const entity graph = builder_graph_find(world, "tst_row");
    int errors = 0;
    const entity build = builder_tst_build(world, graph, float3_zero, &errors);
    entity pieces[4];
    const int count = zox_get_children_by_id(world, build, pieces, 4, zox_id(BuilderPiece));
    zox_tst_check(!errors && count == 2, "it has [%i] pieces, not one from each, [%i] errors", count, errors);
    float sum = 0;
    for (int i = 0; i < count; i++) {
        sum += zox_getv(pieces[i], LocalPosition3D).x;
    }
    zox_tst_check(fabsf(sum - 7) < 0.01f, "they aren't at 1 and 6 east: [%f] together", sum);
    zox_delete(build);
}
