// --model-slices <seed>:<axes>:<names>:<folder>: a realm's models cut into slices, a png a model an axis, then quits
//   (bsh/tools/model_slices.sh)
//  - names: a list ("head,wood"), each a thing of the realm with a model (ModelLink), by its name or its ID; "chicken.3"
//    is the third of its group's models; "list" logs all there are
//  - straight from the voxels at their full depth: <seed>_<name>_<axis>.png, a voxel a square of its own colour, air a
//    checker, a slice's place along the axis over it
//  - seen from the axis' high end: x has y up and z to the left, y has x right and z down, z has x right and y up
#define model_slices_columns 8
#define model_slices_cell 256       // a slice's pixels, whatever its depth
#define model_slices_gap 8
#define model_slices_digit 3        // pixels a dot of a digit
#define model_slices_label (5 * model_slices_digit + model_slices_gap)
#define model_slices_settle 10      // frames past the realm's generation
#define model_slices_most 6000      // frames, then a model still generating is left out

typedef struct {
    int seed;
    char axes[4];
    char names[1000];
    char out[500];
    entity realm;
    int frames;         // since its realm was spawned
} ModelSlices;
zoxc_custom(ModelSlices);

// 3 x 5 dots a digit, a row an octal digit from the top (models can't reach the ui's font)
static const ushort model_slices_digits[] = { 075557, 026227, 071747, 071717, 055711, 074717, 074757, 071111, 075757, 075717 };

// the voxel seen at a slice's column and row
static byte3 model_slices_voxel(byte axis, int side, int slice, int column, int row) {
    const int end = side - 1;
    return axis == 0 ? (byte3) { slice, end - row, end - column } :
        (axis == 1 ? (byte3) { column, slice, row } : (byte3) { column, end - row, slice });
}

static void model_slices_square(byte* rgb, int width, int x, int y, int size, color_rgb c) {
    for (int py = y; py < y + size; py++) {
        for (int px = x; px < x + size; px++) {
            memcpy(&rgb[((size_t) py * width + px) * 3], &c, 3);
        }
    }
}

static void model_slices_number(byte* rgb, int width, int x, int y, int number) {
    char text[8];
    snprintf(text, sizeof(text), "%i", number);
    for (const char* c = text; *c; c++, x += 4 * model_slices_digit) {
        for (int i = 0; i < 15; i++) {
            if (model_slices_digits[*c - '0'] >> (14 - i) & 1) {
                model_slices_square(rgb, width, x + i % 3 * model_slices_digit, y + i / 3 * model_slices_digit,
                    model_slices_digit, (color_rgb) { 255, 255, 255 });
            }
        }
    }
}

// a slice's top left pixel, under its number
static int2 model_slices_at(int slice) {
    return (int2) { model_slices_gap + slice % model_slices_columns * (model_slices_cell + model_slices_gap),
        model_slices_label + slice / model_slices_columns * (model_slices_cell + model_slices_label) };
}

// the picture of every slice, malloced (free it), NULL without the memory
static byte* model_slices_draw(const VoxelNode* voxels, const ColorRGBs* colors, byte depth, byte axis, int2* size) {
    const int side = octree_size(depth), pixels = int_max(2, model_slices_cell / side), half = pixels / 2;
    const color_rgb air[] = { { 34, 36, 46 }, { 104, 110, 132 } }, no_color = { 255, 0, 255 };
    const int2 last = model_slices_at(side - 1);
    *size = (int2) { model_slices_at(int_min(side, model_slices_columns) - 1).x + model_slices_cell + model_slices_gap,
        last.y + model_slices_cell + model_slices_gap };
    byte* rgb = calloc((size_t) size->x * size->y, 3);
    for (int slice = 0; rgb && slice < side; slice++) {
        const int2 at = model_slices_at(slice);
        model_slices_number(rgb, size->x, at.x, at.y - 5 * model_slices_digit - 3, slice);
        for (int i = 0; i < side * side; i++) {
            const int x = at.x + i % side * pixels, y = at.y + i / side * pixels;
            const byte voxel = getv_VoxelNode(voxels, depth, model_slices_voxel(axis, side, slice, i % side, i / side));
            if (voxel) {
                model_slices_square(rgb, size->x, x, y, pixels,
                    colors && voxel <= colors->length ? colors->value[voxel - 1] : no_color);
                continue;
            }
            for (int k = 0; k < 4; k++) {
                model_slices_square(rgb, size->x, x + k % 2 * half, y + k / 2 * half, half, air[(k % 2) ^ (k / 2)]);
            }
        }
    }
    return rgb;
}

// the index'th model of a realm's thing: its own, or one of its group's. 0 past the last
static entity model_slices_model(ecs* world, entity e, int index) {
    const entity model = zox_get_link(world, e, ModelLink);
    if (!zox_valid(model) || zox_has(model, VoxelNode)) {
        return index ? 0 : model;
    }
    entity_array_d* variants = zox_children_collect(world, model, zox_id(VoxelNode));
    const entity variant = index >= 0 && index < (int) variants->size ? variants->data[index] : 0;
    dispose_entity_array_d(variants);
    return variant;
}

// the realm's named things with a model
static entity_array_d* model_slices_things(ecs* world, entity realm) {
    entity_array_d* named = zox_children_collect(world, realm, zox_id(ZoxName));
    entity_array_d* things = create_entity_array_d(initial_dynamic_array_size);
    for (uint i = 0; i < named->size; i++) {
        if (model_slices_model(world, named->data[i], 0)) {
            entity_array_d_add(things, named->data[i]);
        }
    }
    dispose_entity_array_d(named);
    return things;
}

// the thing of an ID, else the first of a name: a chest is a block and a body part
static entity model_slices_named(ecs* world, const entity_array_d* things, const char* name) {
    entity found = 0;
    for (uint i = 0; i < things->size; i++) {
        const entity e = things->data[i];
        const char* id = zox_getn(e);
        if (id && !strcmp(id, name)) {
            return e;
        }
        if (!found && !strcmp(zox_getv(e, ZoxName), name)) {
            found = e;
        }
    }
    return found;
}

// the model of a name, "chicken.3" its group's third
static entity model_slices_find(ecs* world, entity realm, const char* text) {
    char name[64] = "";
    int variant = 1;
    sscanf(text, "%63[^.].%i", name, &variant);
    entity_array_d* things = model_slices_things(world, realm);
    const entity e = model_slices_named(world, things, name);
    dispose_entity_array_d(things);
    return e ? model_slices_model(world, e, variant - 1) : 0;
}

// every name to choose from, a thing by its ID where its name's another's. A block's item has the block's model, once
static void model_slices_list(ecs* world, entity realm) {
    entity_array_d* things = model_slices_things(world, realm);
    for (uint i = 0; i < things->size; i++) {
        const entity e = things->data[i], model = model_slices_model(world, e, 0);
        const char* name = zox_getv(e, ZoxName);
        const entity named = model_slices_named(world, things, name);
        byte repeat = 0;
        for (uint j = 0; j < i && !repeat; j++) {
            repeat = model_slices_model(world, things->data[j], 0) == model;
        }
        if (repeat) {
            continue;
        }
        name = model_slices_model(world, named, 0) == model ? name : zox_getn(e);
        int models = 1;
        while (model_slices_model(world, e, models)) {
            models++;
        }
        if (models > 1) {
            zox_log("[model_slices] %s (.1 to .%i)", name, models);
        } else {
            zox_log("[model_slices] %s", name);
        }
    }
    dispose_entity_array_d(things);
}

static void model_slices_save(ecs* world, const ModelSlices* slices, const char* name, entity model) {
    const VoxelNode* voxels = zox_get(model, VoxelNode);
    const ColorRGBs* colors = zox_get(model, ColorRGBs);
    const byte depth = zox_getv(model, NodeDepth);
    for (const char* axis = slices->axes; *axis; axis++) {
        char path[600];
        const int folder = snprintf(path, sizeof(path), "%s/", slices->out);
        snprintf(path + folder, sizeof(path) - folder, "%i_%s_%c.png", slices->seed, name, *axis);
        for (char* c = path + folder; *c; c++) {
            *c = *c == ' ' ? '_' : *c;
        }
        int2 size;
        spinlock* lock = zox_octree_lock(world, model);
        zox_octree_read_begin(lock);
        byte* rgb = model_slices_draw(voxels, colors, depth, *axis - 'x', &size);
        zox_octree_read_end(lock);
        if (!rgb || !zox_save_png(path, rgb, size.x, size.y)) {
            zox_loge("[model_slices] couldn't write [%s]", path);
        }
        free(rgb);
    }
    zox_log("[model_slices] [%s] cut in [%i] slices", name, octree_size(depth));
}

// 0 if one of its models still generates; wait off: that one's left out
static byte model_slices_all(ecs* world, const ModelSlices* slices, byte wait, byte save) {
    char names[sizeof(slices->names)];
    snprintf(names, sizeof(names), "%s", slices->names);
    for (char* rest = names, *name; (name = strtok_r(rest, ",", &rest));) {
        const entity model = model_slices_find(world, slices->realm, name);
        const byte generating = model && zox_has(model, Generating);
        if (generating && wait) {
            return 0;
        }
        if (save && model && !generating) {
            model_slices_save(world, slices, name, model);
        } else if (save) {
            zox_loge(model ? "[model_slices] [%s] never generated" : "[model_slices] the realm has no model [%s]", name);
        }
    }
    return 1;
}

static void model_slices_step(ecs* world, ModelSlices* slices) {
    if (!slices->realm) {
        if (zox_valid(local_game)) {
            slices->realm = spawn_realm(world, local_game, slices->seed);
            realm_generate_start(world, slices->realm);
        }
        return;
    }
    if (realm_generating(world, slices->realm) || slices->frames++ < model_slices_settle) {
        return;
    }
    if (!strcmp(slices->names, "list")) {
        model_slices_list(world, slices->realm);
    } else if (model_slices_all(world, slices, slices->frames < model_slices_most, 0)) {
        model_slices_all(world, slices, 0, 1);
    } else {
        return;
    }
    engine_end();
}

void model_slices_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ModelSlices);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(ModelSlices, slices);
        model_slices_step(world, slices);
    }
    zox_sys_on_end();
} zoxd_system(model_slices_system);

static void model_slices_launch(ecs* world, const char* text) {
    ModelSlices slices = { 0 };
    if (sscanf(text, "%i:%3[xyz]:%999[^:]:%499[^\n]", &slices.seed, slices.axes, slices.names, slices.out) != 4) {
        zox_loge("[model_slices] expects <seed>:<axes>:<names>:<folder>, not [%s]", text);
        engine_end();
        return;
    }
    const entity e = zox_new();
    zox_set_ptr(e, ModelSlices, slices);
    zox_enable(zox_id(model_slices_system));
}
