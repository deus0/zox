// --texture-sheet <a file of names, a line each>: a sheet of each texture its graph makes, and its faults in words
//  - bash bsh/tool.sh view_texture, view_texture_graph (doc/engine/tools.md)
//  - names: textures of files (find_texture_graph), and files (.graph). Drawn on the cpu, nothing on a screen
//  - a sheet, <name>.png, hard pixels enlarged. Its rows: other seeds; other realms' colours; for a tile its looks by its open sides,
//    an island of them and more of it beside itself; for one with flows a row of frames each, and those as <name>_<flow>_<frame>.png too
#define texture_sheet_columns 8
#define texture_sheet_rows 12
#define texture_sheet_scale 5
#define texture_sheet_gap 1         // pixels of a texture's between two
#define texture_sheet_span 2        // a tile's picture is of this many each way

typedef struct {
    char names[4096];
    char folder[1024];
    lint seed;
    byte graphs;                    // writes each graph with its colours in it instead, for the editor's picture of it
} texture_sheet_asked;
zoxc(TextureSheet, texture_sheet_asked);     // the module's: what the command line said

typedef struct {
    ecs* world;
    entity graph;
    const texture_sheet_asked* asked;
    const char* name;
    int side;                       // a cell's, pixels
    color* sheet;
    int2 size;
    int row, faults;
} texture_sheet_run;

static void texture_sheet_fault(texture_sheet_run* run, const char* text, const char* of) {
    zox_log("[view] %s: fault, %s%s%s", run->name, of, of[0] ? " " : "", text);
    run->faults++;
}

typedef struct {
    int seed, colors;               // 0 its own, the others' after
    byte span, open, odd, spill;
    entity flow;
    float turn;
    int left_out;                   // a step not run, -1 none
} texture_sheet_look;

#define texture_sheet_plain { .span = 1, .left_out = -1 }

static void texture_sheet_draw(texture_sheet_run* run, texture_sheet_look look, TextureData* data, int2* size) {
    ecs* world = run->world;
    *size = int2_multiply1(zox_getv(run->graph, TextureSize), look.span);
    const entity realm = zox_new(), e = spawn_texture(world, prefab_texture, *size);
    spawn_color_theme(world, realm, seed_of(seed_of(run->asked->seed, "realm", look.colors), "colors", 0));
    zox_setv(e, Seed, seed_of(run->asked->seed, run->name, look.seed));
    zox_setv(e, TextureSpan, look.span);
    zox_setv(e, TextureOpen, look.open);
    zox_setv(e, TextureSpill, look.spill);
    zox_setv(e, FlowTurn, look.turn);
    if (look.odd) {
        zox_add(e, TextureOdd);
    }
    if (look.flow) {
        zox_link(world, e, TextureFlowNodeLink, look.flow);
    }
    zox_link(world, e, TextureColorsLink, realm);
    zox_link(world, e, NodeGraphLink, run->graph);
    StackValue values[texture_stack_values_max];
    const int count = texture_stack_values(world, e, values);
    texture_stack_run_without(world, e, run->graph, data, *size, values, count, look.left_out);
    zox_delete(e);
    zox_delete(realm);
}

// part of a picture (from, size) on the sheet, at pixels from the cell's lower left; clear shows the sheet's grey checks
static void texture_sheet_put(texture_sheet_run* run, const TextureData* data, int width, int2 from, int2 size, int column, int2 at) {
    const int2 to = { (column * (run->side + texture_sheet_gap) + texture_sheet_gap + at.x) * texture_sheet_scale,
        (run->row * (run->side + texture_sheet_gap) + run->side + texture_sheet_gap - 1 - at.y) * texture_sheet_scale };
    for (int y = 0; y < size.y * texture_sheet_scale; y++) {
        for (int x = 0; x < size.x * texture_sheet_scale; x++) {
            const int2 p = { to.x + x, to.y + texture_sheet_scale - 1 - y };
            const color c = data->value[(from.y + y / texture_sheet_scale) * width + from.x + x / texture_sheet_scale];
            if (c.a && p.x >= 0 && p.x < run->size.x && p.y >= 0 && p.y < run->size.y) {
                run->sheet[p.y * run->size.x + p.x] = c;
            }
        }
    }
}

static void texture_sheet_show(texture_sheet_run* run, texture_sheet_look look, int column) {
    TextureData data = { 0 };
    int2 size;
    texture_sheet_draw(run, look, &data, &size);
    texture_sheet_put(run, &data, size.x, int2_zero, size, column, int2_zero);
    dispose_TextureData(&data);
}

// a tile's looks: open all round, above and below, left and right, past its corners, odd, over another kind; then an island of them
static void texture_sheet_tile(texture_sheet_run* run) {
    const byte across = texture_open_left | texture_open_right, up = texture_open_bottom | texture_open_top;
    const byte opens[] = { across | up, up, across, texture_open_corners };
    const int half = run->side / 2;
    TextureData looks[5] = { 0 };
    int2 size;
    texture_sheet_look look = texture_sheet_plain;
    look.span = texture_sheet_span;
    for (int i = 0; i < 5; i++) {
        look.open = i < 4 ? opens[i] : 0;
        texture_sheet_draw(run, look, &looks[i], &size);
        if (i < 4) {
            texture_sheet_put(run, &looks[i], size.x, int2_zero, int2_single(run->side), i, int2_zero);
        }
    }
    texture_sheet_look other = texture_sheet_plain;
    other.odd = 1;
    texture_sheet_show(run, other, 4);
    other = (texture_sheet_look) texture_sheet_plain;
    other.spill = up;
    texture_sheet_show(run, other, 5);
    run->row += 3;
    // 3 by 3 with nothing round it, then as many with more of it round it
    for (int i = 0; i < 6 * 6 * 2; i++) {
        const int2 quarter = { i % 6, i / 6 % 6 };
        const byte side = quarter.x == 0 || quarter.x == 5, end = quarter.y == 0 || quarter.y == 5;
        const byte is = i >= 36 ? 4 : side && end ? 0 : end ? 1 : side ? 2 : 4;
        texture_sheet_put(run, &looks[is], size.x, (int2) { quarter.x * half % size.x, quarter.y * half % size.y }, int2_single(half),
            i < 36 ? 0 : 4, (int2) { quarter.x * half, quarter.y * half });
    }
    run->row++;
    // its picture goes on at its other side: no more of a step there than between two columns or rows in it
    const TextureData* plain = &looks[4];
    for (byte way = 0; way < 2; way++) {
        float most = 0, seam = 0;
        for (int a = 0; a < size.x; a++) {
            float step = 0;
            for (int b = 0; b < size.x; b++) {
                const color c = plain->value[way ? a * size.x + b : b * size.x + a];
                const int next = (a + 1) % size.x;
                const color d = plain->value[way ? next * size.x + b : b * size.x + next];
                step += abs(c.r - d.r) + abs(c.g - d.g) + abs(c.b - d.b);
            }
            seam = a == size.x - 1 ? step : seam;
            most = a == size.x - 1 ? most : float_max(most, step);
        }
        if (seam > most * 1.25f) {
            texture_sheet_fault(run, "don't meet beside another of it", way ? "its top and bottom" : "its left and right");
        }
    }
    for (int i = 0; i < 5; i++) {
        dispose_TextureData(&looks[i]);
    }
}

static const char* texture_sheet_flow_name(ecs* world, entity node) {
    const char* name = zox_get(node, ZoxName)->value;
    const char* label = strchr(name, ' ');
    return label ? label + 1 : name;
}

static void texture_sheet_flow(texture_sheet_run* run, entity node, int frames) {
    for (int i = 0; i < frames; i++) {
        texture_sheet_look look = texture_sheet_plain;
        look.flow = node;
        look.turn = (float) i / frames;
        TextureData data = { 0 };
        int2 size;
        texture_sheet_draw(run, look, &data, &size);
        if (i < texture_sheet_columns) {
            texture_sheet_put(run, &data, size.x, int2_zero, size, i, int2_zero);
        }
        char path[1200];
        snprintf(path, sizeof(path), "%s/%s_%s_%02i.png", run->asked->folder, run->name, texture_sheet_flow_name(run->world, node), i);
        for (int p = 0; p < size.x * (size.y / 2); p++) {       // a png's first row is its top
            const int other = (size.y - 1 - p / size.x) * size.x + p % size.x;
            const color c = data.value[p];
            data.value[p] = data.value[other];
            data.value[other] = c;
        }
        zox_save_png_rgba(path, data.value, size.x, size.y);
        dispose_TextureData(&data);
    }
    run->row++;
}

// every seed, look and frame that could show a step
static int texture_sheet_looks(texture_sheet_run* run, const entity* flows, const byte* frames, int flows_count, texture_sheet_look* looks, int most) {
    ecs* world = run->world;
    int count = 0;
    for (int seed = 0; seed < 12 && count < most; seed++) {
        texture_sheet_look look = texture_sheet_plain;
        look.seed = seed;
        look.odd = seed & 1;
        look.open = zox_has(run->graph, TextureTile) ? 15 : 0;
        look.spill = seed == 11 ? 15 : 0;
        looks[count++] = look;
    }
    for (int i = 0; i < flows_count; i++) {
        for (int j = 0; j < frames[i] && count < most; j++) {
            texture_sheet_look look = texture_sheet_plain;
            look.seed = j;
            look.flow = flows[i];
            look.turn = (float) j / frames[i];
            looks[count++] = look;
        }
    }
    return count;
}

#define texture_sheet_looks_most 64

// a line is left out: some picture has to differ, or it does nothing (a colour used nowhere, a part all hidden)
static void texture_sheet_lines(texture_sheet_run* run, const entity* flows, const byte* frames, int flows_count) {
    ecs* world = run->world;
    texture_sheet_look looks[texture_sheet_looks_most];
    TextureData whole[texture_sheet_looks_most] = { 0 };
    const int count = texture_sheet_looks(run, flows, frames, flows_count, looks, texture_sheet_looks_most);
    const byte tile = zox_has(run->graph, TextureTile);
    int drawn = 0;
    byte touches = 0;
    int2 size;
    for (int i = 0; i < count; i++) {
        texture_sheet_draw(run, looks[i], &whole[i], &size);
        for (int p = 0; p < whole[i].length; p++) {
            const int2 at = { p % size.x, p / size.x };
            if (whole[i].value[p].a) {
                drawn++;
                touches |= at.x == 0 ? 1 : at.x == size.x - 1 ? 2 : 0;
                touches |= at.y == 0 ? 4 : at.y == size.y - 1 ? 8 : 0;
            }
        }
    }
    if (!drawn) {
        texture_sheet_fault(run, "nothing is drawn", "");
    }
    // a picture of parts (its corners clear) goes past its frame
    const byte parts = drawn && !whole[0].value[0].a && !whole[0].value[size.x * size.y - 1].a;
    const char* const sides[] = { "left", "right", "bottom", "top" };
    for (byte i = 0; i < 4 && !tile && parts; i++) {     // one that stands touches its bottom
        if (i != 2 && touches & (1 << i)) {
            texture_sheet_fault(run, "side is touched, it may be cut there", sides[i]);
        }
    }
    const GraphStack* stack = graph_stack(world, run->graph);
    for (int step = 0; step < stack->count && drawn; step++) {
        const entity node = stack->steps[step].node;
        byte differs = zox_has(node, TextureFlowNode) || zox_has(node, TextureOutputNode);
        for (int i = 0; i < count && !differs; i++) {
            TextureData data = { 0 };
            texture_sheet_look look = looks[i];
            look.left_out = step;
            texture_sheet_draw(run, look, &data, &size);
            differs = memcmp(data.value, whole[i].value, data.length * sizeof(color)) != 0;
            dispose_TextureData(&data);
        }
        if (!differs) {
            char line[96];
            snprintf(line, sizeof(line), "line %i after the first, [%s],", step + 1, zox_get(node, ZoxName)->value);
            texture_sheet_fault(run, "changes nothing in any seed or frame", line);
        }
    }
    for (int i = 0; i < count; i++) {
        dispose_TextureData(&whole[i]);
    }
}

static void texture_sheet_one(ecs* world, const texture_sheet_asked* asked, entity graph, const char* name) {
    texture_sheet_run run = { .world = world, .graph = graph, .asked = asked, .name = name, .side = zox_getv(graph, TextureSize).x };
    const int cell = run.side + texture_sheet_gap;
    run.size = (int2) { (texture_sheet_columns * cell + texture_sheet_gap) * texture_sheet_scale, (texture_sheet_rows * cell + texture_sheet_gap) * texture_sheet_scale };
    run.sheet = malloc(run.size.x * run.size.y * sizeof(color));
    for (int i = 0; i < run.size.x * run.size.y; i++) {
        const byte light = ((i % run.size.x / 10) + (i / run.size.x / 10)) & 1;
        run.sheet[i] = light ? (color) { 84, 86, 92, 255 } : (color) { 76, 78, 84, 255 };
    }
    entity flows[8];
    byte frames[8];
    int flows_count = 0;
    const GraphStack* stack = graph_stack(world, graph);
    StackRun steps = { .world = world, .stack = stack };
    for (int i = 0; i < stack->count && flows_count < 8; i++) {
        steps.step = &stack->steps[i];
        if (zox_has(steps.step->node, TextureFlowNode)) {
            flows[flows_count] = steps.step->node;
            frames[flows_count++] = texture_input_byte(&steps, zox_id(PinCount), 1);
        }
    }
    for (int row = 0; row < 2; row++, run.row++) {
        for (int i = 0; i < texture_sheet_columns; i++) {
            texture_sheet_look look = texture_sheet_plain;
            look.seed = row ? 0 : i;
            look.colors = row ? i : 0;
            texture_sheet_show(&run, look, i);
        }
    }
    if (zox_has(graph, TextureTile)) {
        texture_sheet_tile(&run);
    }
    for (int i = 0; i < flows_count; i++) {
        texture_sheet_flow(&run, flows[i], frames[i]);
    }
    texture_sheet_lines(&run, flows, frames, flows_count);
    char path[1200];
    snprintf(path, sizeof(path), "%s/%s.png", asked->folder, name);
    zox_save_png_rgba(path, run.sheet, run.size.x, (run.row * cell + texture_sheet_gap) * texture_sheet_scale);
    free(run.sheet);
    zox_log("[view] %s: %i lines, %i flows, %i faults", name, stack->count - 1, flows_count, run.faults);
}

// the editor has no realm: graph's picks as the first realm of its sheet has them
static void texture_sheet_colors(ecs* world, entity graph, lint seed) {
    const entity realm = zox_new();
    spawn_color_theme(world, realm, seed_of(seed_of(seed, "realm", 0), "colors", 0));
    const GraphStack* stack = graph_stack(world, graph);
    for (byte i = 0; i < stack->variables_count; i++) {
        const entity variable = stack->variables[i], pick = zox_get_link(world, variable, ValueLink);
        if (pick && zox_has(pick, ColorPick)) {
            zox_setv(variable, ColorValue, find_color_like(world, realm, pick, color_white));
        }
    }
    zox_delete(realm);
}

void texture_sheet_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    zox_sys_begin();
    zox_sys_in(TextureSheet);
    const texture_sheet_asked* asked = &TextureSheet_[0].value;
    char line[512];
    for (const char* at = asked->names; *at; at += strcspn(at, "\n"), at += *at == '\n') {
        snprintf(line, sizeof(line), "%.*s", (int) strcspn(at, "\n"), at);
        const size_t length = strlen(line);
        const byte is_file = length > 6 && !strcmp(line + length - 6, ".graph");
        const entity graph = !line[0] ? 0 : is_file ? load_nodegraph(world, 0, line) : find_texture_graph(world, line);
        if (!line[0]) {
            continue;
        }
        if (!graph || !zox_has(graph, TextureGraph) || !zox_has(graph, TextureSize)) {
            zox_log("[view] %s: fault, %s", line, is_file ? "it isn't a texture's file, or a wrong one" : "no file has a texture called that");
            continue;
        }
        char name[64];
        snprintf(name, sizeof(name), "%s", zox_get(graph, ZoxName)->value);
        if (asked->graphs) {
            char path[1200];
            snprintf(path, sizeof(path), "%s/%s.graph", asked->folder, name);
            texture_sheet_colors(world, graph, asked->seed);
            save_nodegraph(world, graph, path);
        } else {
            texture_sheet_one(world, asked, graph, name);
        }
    }
    zox_log("[view] done");
    zox_disable(it->system);
    engine_end();
    zox_sys_on_end();
} zoxd_system(texture_sheet_system);

static void texture_sheet_event(iter* it) {
    zox_sys_world();
    const entity textures = zox_lookup(world, "textures");
    texture_sheet_asked* asked = &zox_getm(textures, TextureSheet)->value;
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (!launch_argument(world, it->entities[i], textures, argv)) {
            continue;
        }
        if (!strcmp(argv[1], "--texture-sheet-out")) {
            snprintf(asked->folder, sizeof(asked->folder), "%s", argv[2]);
        } else if (!strcmp(argv[1], "--texture-sheet-seed")) {
            asked->seed = atoll(argv[2]);
        } else if (!strcmp(argv[1], "--texture-sheet-graphs")) {
            asked->graphs = 1;
        } else if (!strcmp(argv[1], "--texture-sheet")) {
            FILE* file = fopen(argv[2], "r");
            const size_t length = file ? fread(asked->names, 1, sizeof(asked->names) - 1, file) : 0;
            asked->names[length] = 0;
            if (file) {
                fclose(file);
            }
            zox_enable(zox_id(texture_sheet_system));
        }
    }
}

static void import_texture_sheet(ecs* world) {
    zoxd(TextureSheet);
    const entity textures = zox_lookup(world, "textures");
    const texture_sheet_asked asked = { .seed = 1 };
    zox_setv(textures, TextureSheet, asked);
    // off until it's asked for, as the graph tool's
    zox_system_immediate(texture_sheet_system, zoxp_update, [in] textures.TextureSheet);
    zox_disable(zox_id(texture_sheet_system));
    static const char* launch_args[] = { "--texture-sheet-out", "--texture-sheet-seed", "--texture-sheet-graphs", "--texture-sheet" };
    spawn_launch_args(world, textures, launch_args, 4);
    zox_on_add(texture_sheet_event, [none] args.ArgInvoke);
}
