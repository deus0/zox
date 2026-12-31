// --model-sheet <a file of names, a line each>: a sheet of each block or item its graph makes, and its faults in words (graph_faults.c)
//  - bash bsh/tool.sh view_block, view_block_graph, view_item, view_item_graph (doc/engine/tools.md)
//  - names: blocks or items of a realm, and graph files (.graph), a file drawn in the realm's colours as if it was one of its own
//  - only what's asked for is made: a realm's theme for files, its blocks too for their names, all of it for items'
//  - a sheet, <name>.bmp: from four corners and below, its sides and top, three on a floor (an item's icon), other seeds
#define model_sheet_wait 6000        // frames until a model never built is left out
#define model_sheet_drawn 12         // frames for labels and meshes to be on the gpu

static void model_sheet_stage(model_sheet* view, byte stage) {
    view->stage = stage;
    view->frames = 0;
}

// the index'th of its names, 0 past the last
static byte model_sheet_name(const model_sheet* view, char* name, int size) {
    const char* at = view->names;
    for (int i = 0; i < view->index && at; i++) {
        at = strchr(at, '\n');
        at = at ? at + 1 : NULL;
    }
    snprintf(name, size, "%.*s", at ? (int) strcspn(at, "\n") : 0, at ? at : "");
    return name[0] != 0;
}

static byte model_sheet_is_file(const char* name) {
    const size_t length = strlen(name);
    return length > 6 && !strcmp(name + length - 6, ".graph");
}

// a realm made as far as its names need
static void model_sheet_realm(ecs* world, model_sheet* view) {
    byte named = 0;
    char name[512];
    for (view->index = 0; model_sheet_name(view, name, sizeof(name)); view->index++) {
        named |= !model_sheet_is_file(name);
    }
    view->index = 0;
    view->realm = spawn_realm(world, local_game, view->seed);
    if (named && view->items) {
        realm_generate_start(world, view->realm);
        return;
    }
    zox_setv(view->realm, GenerateCounter, 1 + named);
    zox_add(view->realm, GenerateTheme);
    if (named) {
        zox_add(view->realm, GenerateBlocks);
    }
}

static byte model_sheet_realm_ready(ecs* world, const model_sheet* view) {
    return !realm_generating(world, view->realm) && !zox_has(view->realm, GenerateTheme) && !zox_has(view->realm, GenerateBlocks);
}

// a plain cube to stand things on
static entity spawn_model_sheet_floor(ecs* world) {
    const entity graph = spawn_model_graph(world, 0, "view floor", 0);
    entity last = graph;
    block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_box(world, &last, 1, byte3_zero, byte3_single(16), 1);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    const entity model = spawn_model_lods_generated(world, 0, "view floor", graph, (color) { 128, 124, 120, 255 }, realm_blocks_view_depth, 1);
    zox_set_parent(world, graph, model);
    return model;
}

// only while there's something to look at: they're most of a frame's cost in software
static void model_sheet_cameras(ecs* world, model_sheet* view) {
    for (int i = 0; i < model_sheet_views; i++) {
        float4 cell = viewport_grid_cell(i, model_sheet_columns, model_sheet_rows);
        cell.x *= i == 10 ? 2 : 1;      // the row on a floor's wide
        view->cameras[i] = i == 11 ? 0 : spawn_view_camera(world, cell);
    }
}

// the realm's other models never made
static void model_sheet_others(ecs* world, const model_sheet* view) {
    entity_array_d* running = zox_each_collect(world, zox_id(ModelRun));
    for (size_t i = 0; i < running->size; i++) {
        if (running->data[i] != view->floor && running->data[i] != view->models[0]) {
            zox_remove(running->data[i], ModelRun);
        }
    }
    dispose_entity_array_d(running);
}

static void model_sheet_begin(ecs* world, model_sheet* view) {
    view_hide_menu(world);
    view->floor = spawn_model_sheet_floor(world);
    model_sheet_realm(world, view);
    model_sheet_stage(view, 1);
}

// source's own colours and sizes on another model of its graph
static void model_sheet_values(ecs* world, entity source, entity graph, entity model) {
    entity values[node_variables_max];
    const uint count = zox_get_children_by_id(world, source, values, node_variables_max, zox_id(NodeVariable));
    for (uint i = 0; i < count; i++) {
        NodegraphProperty value;
        if (nodegraph_value_property(world, values[i], &value)) {
            StackData data = { 0 };
            memcpy(&data, zox_get_id(values[i], value.component), zox_id_size(value.component));
            model_run_set(world, model, graph, zox_get(values[i], ZoxName)->value, value.component, data);
        }
    }
}

// source again from its graph for each seed, the first its own and its steps kept; with no graph a copy
static void model_sheet_models(ecs* world, model_sheet* view, entity source, const char* name) {
    view->graph = zox_get_link(world, source, NodeGraphLink);
    for (int i = 0; i < model_sheet_seeds; i++) {
        view->models[i] = 0;
        if (!view->graph) {
            view->models[i] = i ? 0 : spawn_view_model_copy(world, source, name);
            continue;
        }
        const entity model = spawn_model_lods_generated(world, 0, name, view->graph, zox_getv(source, Color), zox_getv(source, NodeDepth),
            i ? seed_of(view->seed, name, i) : zox_getv(source, Seed));
        model_sheet_values(world, source, view->graph, model);
        view_model_materials(world, model, source);
        if (!i) {
            zox_add(model, StackSnapshots);
        }
        view->models[i] = model;
    }
}

static void model_sheet_clone(ecs* world, model_sheet* view, entity mesh, int camera, float3 position) {
    if (view->clones_count < model_sheet_clones) {
        view->clones[view->clones_count++] = spawn_view_clone(world, mesh, view->cameras[camera], position);
    }
}

// a cell's text, at its top left
static void model_sheet_label(ecs* world, model_sheet* view, int cell, const char* text) {
    if (view->labels_count == model_sheet_labels) {
        return;
    }
    const int2 window = zox_getv(main_app, WindowSize);
    const int margin = 6 * ui_scale;
    const int2 at = { window.x * (cell % model_sheet_columns) / model_sheet_columns + margin,
        window.y - window.y * (cell / model_sheet_columns) / model_sheet_rows - margin * 2 };
    const byte font = int_min(7 * ui_scale, (window.x / model_sheet_columns - margin * 4) / (int) strlen(text));
    view->labels[view->labels_count++] = spawn_view_label(world, zox_get_link(world, zox_players[0], CanvasLink), at, text, font, zox_alignment_left);
}

// an item's icon in the wide cell
static void model_sheet_icon(ecs* world, model_sheet* view) {
    const entity texture = zox_get_link(world, view->thing, TextureLink), canvas = zox_get_link(world, zox_players[0], CanvasLink);
    if (!zox_valid(texture) || view->labels_count == model_sheet_labels) {
        zox_log("[view] %s: no icon", zox_get(view->thing, ZoxName)->value);
        return;
    }
    const TextureData* pixels = zox_get(texture, TextureData);
    int drawn = 0;
    for (int i = 0; i < pixels->length; i++) {
        drawn += pixels->value[i].a != 0;
    }
    if (!drawn) {
        zox_log("[view] %s: fault, its icon is blank", zox_get(view->thing, ZoxName)->value);
    }
    const int2 window = zox_getv(main_app, WindowSize);
    const int size = window.y / model_sheet_rows * 3 / 4;
    view->labels[view->labels_count++] = spawn_image(world, prefab_element, canvas, canvas,
        (int2) { window.x / model_sheet_columns, window.y / model_sheet_rows / 2 }, int2_single(size), float2_zero, 10, 0, texture);
}

static void model_sheet_show(ecs* world, model_sheet* view, const char* name) {
    const float3 directions[] = { { 1, 1.2f, 1 }, { -1, 1.2f, 1 }, { -1, 1.2f, -1 }, { 1, 1.2f, -1 }, { 1, -1.2f, 1 },
        { 0, 0, 1 }, { 1, 0, 0 }, { 0, 0, -1 }, { -1, 0, 0 }, { 0, 1, 0.001f } };
    static const char* const texts[] = { "front +z", "its left +x", "back", "its right", "top" };
    const entity mesh = view_model_mesh(world, view->models[0]);
    const float side = octree_size(zox_getv(view->models[0], NodeDepth)) * vox_model_scale;
    float3 centre = float3_zero, lower, upper;
    float radius = side * 0.8f;     // its cube's, so where it stands in it shows
    if (view->items) {
        mesh_box(world, mesh, &lower, &upper);
        const entity glass = mesh_see_through_of(world, mesh);
        if (glass) {
            float3 glass_lower, glass_upper;
            mesh_box(world, glass, &glass_lower, &glass_upper);
            lower = float3_min(lower, glass_lower);
            upper = float3_max(upper, glass_upper);
        }
        box_sphere(lower, upper, &centre, &radius);
    }
    model_sheet_cameras(world, view);
    const float3 at = float3_sub(dbg_view_spot, centre);
    for (int i = 0; i < 10; i++) {
        model_sheet_clone(world, view, mesh, i, at);
        view_camera_fit(world, view->cameras[i], float3_normalize(directions[i]), i < 5 || view->items ? radius : radius * 0.8f);
        if (i >= 5) {
            model_sheet_label(world, view, i, texts[i - 5]);
        }
    }
    if (view->items) {
        view_camera_fit(world, view->cameras[10], float3_forward, radius);     // nothing in it, over what the main one sees
        if (view->thing) {
            model_sheet_icon(world, view);     // a file alone has none made yet
        }
    } else {
        const entity floor = view_model_mesh(world, view->floor);
        const float floor_side = octree_size(realm_blocks_view_depth) * vox_model_scale;
        for (int i = -1; i <= 1; i++) {
            model_sheet_clone(world, view, mesh, 10, float3_add(at, (float3) { i * side, side * 0.2f, 0 }));
        }
        for (int i = -1; i <= 1; i++) {
            model_sheet_clone(world, view, floor, 10, float3_add(dbg_view_spot, (float3) { i * floor_side, side * 0.2f - (side + floor_side) * 0.5f, 0 }));
        }
        view_camera_fit(world, view->cameras[10], float3_normalize((float3) { 0.5f, 0.7f, 1 }), side * 1.6f);
    }
    for (int i = 1; i < model_sheet_seeds; i++) {
        const entity other = view_model_mesh(world, view->models[i]);
        if (other) {
            model_sheet_clone(world, view, other, 11 + i, at);
            view_camera_fit(world, view->cameras[11 + i], float3_normalize(directions[0]), radius);
        }
    }
    model_sheet_label(world, view, 0, name);
    if (view->models[1]) {
        model_sheet_label(world, view, 12, "other seeds");
    }
}

// the pick a colour is realm's for, a name's own first, varied by its seed as blocks' fills are; 0 if none: made by its code
static entity model_sheet_pick(ecs* world, entity realm, const char* name, color is, lint seed) {
    static const float varies[] = { 0, 0.2f, 0.3f, 0.35f, 0.4f, 0.5f };      // how far fills go
    entity found = name ? find_color_pick(world, name, NULL, 0) : 0;
    entity_array_d* picks = zox_each_collect(world, zox_id(ColorPick));
    for (size_t i = 0; i <= picks->size; i++) {
        const entity pick = i ? picks->data[i - 1] : found;
        const color c = pick ? find_color_like(world, realm, pick, color_white) : color_white;
        found = 0;
        for (byte j = 0; pick && j < (name ? 1 : sizeof(varies) / sizeof(*varies)); j++) {
            found = color_equals(j ? vary_color(c, seed, varies[j]) : c, is) ? pick : found;
        }
        if (found) {
            break;
        }
    }
    dispose_entity_array_d(picks);
    return found;
}

// what a block's code says of it put on its graph, as its file would: its picks, sounds and health (its tag isn't known)
static void model_sheet_describe(ecs* world, const model_sheet* view, entity source) {
    const entity graph = view->graph, thing = view->thing;
    const color fill = zox_getv(source, Color);
    entity pick = zox_get_link(world, graph, ValueLink);
    if (!pick) {
        pick = model_sheet_pick(world, view->realm, NULL, fill, zox_getv(source, Seed));
        if (pick) {
            zox_link(world, graph, ValueLink, pick);
        } else if (!view->items) {
            zox_log("[view] %s: fault, no pick is its fill, write fill= in its file by hand", zox_get(thing, ZoxName)->value);
        }
    }
    entity variables[node_variables_max];
    const uint count = zox_get_children_by_id(world, graph, variables, node_variables_max, zox_id(NodeVariable));
    for (uint i = 0; i < count; i++) {
        const char* name = zox_get(variables[i], ZoxName)->value;
        const entity value = model_run_value(world, source, graph, name);
        pick = zox_has(value, ColorValue) && !zox_get_link(world, variables[i], ValueLink) ?
            model_sheet_pick(world, view->realm, name, zox_getv(value, ColorValue), 0) : 0;
        if (pick) {
            zox_link(world, variables[i], ValueLink, pick);
        }
    }
    if (!thing || zox_has(graph, BlockGraph)) {
        return;
    }
    const entity hit = zox_get_link(world, thing, HitSoundLink), smash = zox_get_link(world, thing, BreakSoundLink);
    if (hit) {
        zox_link(world, graph, HitSoundLink, hit);
    }
    if (zox_has(thing, BlockSmash) && smash) {
        zox_add(graph, BlockSmash);
        zox_link(world, graph, BreakSoundLink, smash);
    }
    if (zox_has(thing, BlockDecor)) {
        zox_add(graph, BlockDecor);
    }
    if (zox_has(thing, BlockHealth)) {
        zox_setv(graph, BlockHealth, zox_getv(thing, BlockHealth));
    }
}

// its graph alone, with source's colours in it: for the nodegraph tool, which has no realm, game or picks
static void model_sheet_alone(ecs* world, const model_sheet* view, entity source) {
    const entity graph = view->graph;
    entity variables[node_variables_max];
    const uint count = zox_get_children_by_id(world, graph, variables, node_variables_max, zox_id(NodeVariable));
    for (uint i = 0; i < count; i++) {
        const entity value = model_run_value(world, source, graph, zox_get(variables[i], ZoxName)->value);
        NodegraphProperty property;
        if (value != variables[i] && nodegraph_value_property(world, value, &property)) {
            zox_set_id_bytes(variables[i], property.component, zox_id_size(property.component), zox_get_id(value, property.component));
        }
        zox_unlink_all(world, variables[i], ValueLink);
    }
    zox_setv(graph, Color, zox_getv(source, Color));
    zox_unlink_all(world, graph, ValueLink);
    zox_remove(graph, BlockGraph);      // what a block is stays here
    zox_remove(graph, ItemGraph);
    zox_remove(graph, BlockSmash);
    zox_remove(graph, BlockHealth);
}

static void model_sheet_clear(ecs* world, model_sheet* view) {
    for (int i = 0; i < model_sheet_seeds; i++) {
        zox_delete_safe(view->models[i]);
        view->models[i] = 0;
    }
    for (int i = 0; i < view->clones_count; i++) {
        zox_delete_safe(view->clones[i]);
    }
    for (int i = 0; i < view->labels_count; i++) {
        zox_delete_safe(view->labels[i]);
    }
    for (int i = 0; i < model_sheet_views; i++) {
        zox_delete_safe(view->cameras[i]);
        view->cameras[i] = 0;
    }
    view->clones_count = view->labels_count = 0;
    view->thing = view->graph = 0;
}

static void model_sheet_next(ecs* world, entity e, model_sheet* view) {
    char name[512];
    model_sheet_clear(world, view);
    view->index++;
    if (model_sheet_name(view, name, sizeof(name))) {
        model_sheet_stage(view, 1);
        return;
    }
    zox_log("[view] done");
    zox_remove(e, DrawModelSheet);
    engine_end();
}

static void model_sheet_fail(ecs* world, entity e, model_sheet* view, const char* name, const char* why) {
    zox_log("[view] %s: fault, %s", name, why);
    model_sheet_next(world, e, view);
}

// a name's file: a block is made one of the realm's, any other a model alone
static entity model_sheet_spawn(ecs* world, const model_sheet* view, entity* thing) {
    if (zox_has(view->graph, BlockGraph)) {
        *thing = spawn_realm_graph_block(world, view->realm, view->seed, view->graph);
        return 0;
    }
    const entity pick = zox_get_link(world, view->graph, ValueLink);
    const color fill = pick ? find_color_like(world, view->realm, pick, color_white) : color_white;
    const char* name = zox_get(view->graph, ZoxName)->value;
    const entity model = spawn_model_lods_generated(world, 0, name, view->graph, fill, realm_blocks_view_depth, seed_of(view->seed, name, 0));
    set_model_graph_picks(world, view->realm, view->graph, model, NULL, 0);
    return model;
}

static void model_sheet_save(ecs* world, entity e, model_sheet* view, const char* name) {
    char path[1100];
    snprintf(path, sizeof(path), "%s/%s.graph", view->out, name);
    const byte saved = view->write ? save_nodegraph_lines(world, view->graph, view->items ? zox_id(ItemGraph) : zox_id(BlockGraph), name, path) :
        save_nodegraph(world, view->graph, path);
    if (saved) {
        zox_log("[view] %s: written to [%s]", name, path);
        model_sheet_next(world, e, view);
    } else {
        model_sheet_fail(world, e, view, name, "its graph couldn't be written");
    }
}

// its stages: the app ready, a realm made, a name's thing found or its file read, its model made, its seeds' meshes built, shown, drawn, saved
static void model_sheet_step(ecs* world, entity e, model_sheet* view) {
    char text[512];
    model_sheet_name(view, text, sizeof(text));
    const char* slash = strrchr(text, '/');
    char name[64];
    snprintf(name, sizeof(name), "%.*s", model_sheet_is_file(text) ? (int) strlen(slash ? slash + 1 : text) - 6 : 63, slash ? slash + 1 : text);
    view->frames++;
    if (view->stage == 0) {
        if (view_tools_ready(world)) {
            model_sheet_begin(world, view);
        }
    } else if (view->stage == 1) {
        if (view->frames < 3 || !model_sheet_realm_ready(world, view)) {
            return;
        }
        if (!view->index && !view->items) {
            model_sheet_others(world, view);
        }
        if (model_sheet_is_file(text)) {
            view->graph = load_nodegraph(world, 0, text);
        } else {
            view->thing = realm_blocks_view_named(world, view->realm, text);
        }
        if (!view->graph && !view->thing) {
            model_sheet_fail(world, e, view, name, model_sheet_is_file(text) ? "its file is refused" : "the realm has none called that");
            return;
        }
        model_sheet_stage(view, 2);
    } else if (view->stage == 2) {
        if (view->graph) {
            view->models[0] = model_sheet_spawn(world, view, &view->thing);
        }
        model_sheet_stage(view, 3);
    } else if (view->stage == 3) {
        // its model as the realm made it, then each seed's of its own
        const entity source = view->models[0] ? view->models[0] : realm_blocks_view_vox(world, view->thing);
        if (view->frames < 2 || (source && !zox_get_link(world, source, NodeGraphLink) && zox_has(source, Generating) && view->frames < model_sheet_wait)) {
            return;
        }
        if (!source) {
            model_sheet_fail(world, e, view, name, "it has no model");
            return;
        }
        view->graph = zox_get_link(world, source, NodeGraphLink);
        if (view->write || view->graphs) {
            if (!view->graph) {
                model_sheet_fail(world, e, view, name, "no graph makes its model");
                return;
            }
            if (view->write) {
                model_sheet_describe(world, view, source);
            } else {
                model_sheet_alone(world, view, source);
            }
            model_sheet_stage(view, 7);
            return;
        }
        model_sheet_models(world, view, source, name);
        model_sheet_stage(view, 4);
    } else if (view->stage == 4) {
        const entity icon = view->items && view->thing ? zox_get_link(world, view->thing, TextureLink) : 0;
        byte built = view_model_mesh(world, view->floor) && !(icon && texture_generating(world, icon));
        for (int i = 0; i < model_sheet_seeds; i++) {
            built &= !view->models[i] || view_model_mesh(world, view->models[i]);
        }
        if (!built) {
            if (view->frames >= model_sheet_wait) {
                model_sheet_fail(world, e, view, name, "it never built, is it empty?");
            }
            return;
        }
        if (view->graph) {
            graph_faults_say(world, name, view->graph, view->models, model_sheet_seeds, !view->items,
                view->items ? 1 : block_cube_blocks(world, view->thing));
        } else {
            zox_log("[view] %s: no graph makes its model, its faults not looked for", name);
        }
        model_sheet_show(world, view, name);
        model_sheet_stage(view, 5);
    } else if (view->stage == 5) {
        if (view->frames == model_sheet_drawn) {
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s/%s.bmp", view->out, name);
            model_sheet_stage(view, 6);
        }
    } else if (view->stage == 6) {
        if (!zox_screenshot_request[0]) {
            model_sheet_next(world, e, view);
        }
    } else {
        model_sheet_save(world, e, view, name);
    }
}

void model_sheet_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ModelSheet);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(ModelSheet, view);
        model_sheet_step(world, e, &view->value);
    }
    zox_sys_on_end();
} zoxd_system(model_sheet_system);

// its launch arguments, into its component
static void model_sheet_argument(ecs* world, const char* arg, const char* text) {
    const entity e = zox_lookup(world, "model_sheet");
    model_sheet* view = &zox_getm(e, ModelSheet)->value;
    if (!strcmp(arg, "--model-sheet")) {
        FILE* file = fopen(text, "r");
        if (file) {
            view->names[fread(view->names, 1, sizeof(view->names) - 1, file)] = 0;
            fclose(file);
        }
        zox_add(e, DrawModelSheet);
        zox_enable(zox_id(model_sheet_system));
    } else if (!strcmp(arg, "--model-sheet-out")) {
        snprintf(view->out, sizeof(view->out), "%s", text);
    } else if (!strcmp(arg, "--model-sheet-write")) {
        view->write = 1;
    } else if (!strcmp(arg, "--model-sheet-seed")) {
        view->seed = int_max(1, atoi(text));
    } else if (!strcmp(arg, "--model-sheet-items")) {
        view->items = 1;
    } else if (!strcmp(arg, "--model-sheet-graphs")) {
        view->graphs = 1;
    }
}

static void spawn_model_sheets(ecs* world) {
    // off till its launch argument asks for a run, a tool never on in a game (tst pipeline_syncs)
    zox_system_1(
        model_sheet_system,
        zoxp_dbg_end,
        [out] debug.ModelSheet,
        [none] debug.DrawModelSheet
    );
    zox_disable(zox_id(model_sheet_system));
    static const char* launch_args[] = { "--model-sheet", "--model-sheet-out", "--model-sheet-write", "--model-sheet-seed", "--model-sheet-items",
        "--model-sheet-graphs" };
    spawn_launch_args(world, zox_lookup(world, "debug"), launch_args, 6);
    const entity e = zox_new();
    zox_set_name(e, "model_sheet");
    zox_set(e, ModelSheet, { { .seed = 1, .out = "." } });
}
