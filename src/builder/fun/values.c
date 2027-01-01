// A node's inputs, the value it has of its own or else what it is without one
float builder_float(const builder_step* s, entity role, float otherwise) {
    const FloatValue* value = stack_input(s->stack, role, zox_id(FloatValue));
    return value ? value->value : otherwise;
}

float2 builder_float2(const builder_step* s, entity role, float2 otherwise) {
    const Float2Value* value = stack_input(s->stack, role, zox_id(Float2Value));
    return value ? value->value : otherwise;
}

float3 builder_float3(const builder_step* s, entity role, float3 otherwise) {
    const Float3Value* value = stack_input(s->stack, role, zox_id(Float3Value));
    return value ? value->value : otherwise;
}

byte builder_byte(const builder_step* s, entity role, byte otherwise) {
    const ByteValue* value = stack_input(s->stack, role, zox_id(ByteValue));
    return value ? value->value : otherwise;
}

static byte builder_has_input(const builder_step* s, entity role) {
    return stack_input_source(s->stack, role) != 0;
}

static void builder_refuse(const builder_step* s, const char* why) {
    ecs* world = s->run->world;
    s->run->errors++;
    zox_loge("[build] [%s]'s [%s]: %s", s->run->name, zox_get(s->stack->step->node, ZoxName)->value, why);
}

static builder_value* builder_value_of(const builder_step* s, const StackInput* input, byte type) {
    builder_value* value = input->variable ? &s->values[input->variable - 1] : NULL;
    if (!value || value->type != type) {
        builder_refuse(s, value && value->type ? "an input is of another type" : "an input has nothing on it");
        return NULL;
    }
    return value;
}

builder_value* builder_in(const builder_step* s, entity role, byte type) {
    const StackInput input = stack_input_find(s->stack, role);
    return builder_value_of(s, &input, type);
}

static builder_value* builder_in_type(const builder_step* s, entity role, byte* type) {
    const StackInput input = stack_input_find(s->stack, role);
    *type = input.variable ? s->values[input.variable - 1].type : builder_nothing;
    return *type ? &s->values[input.variable - 1] : NULL;
}

// what its output is wired to, NULL if nothing reads it
static builder_value* builder_out(const builder_step* s) {
    ecs* world = s->run->world;
    const entity pin = find_node_pin(world, s->stack->step->node, zox_id(NodeOutput), zox_id(PinOut));
    const byte place = pin ? graph_stack_variable(s->stack->stack, zox_get_link(world, pin, VariableLink)) : 0;
    return place ? &s->values[place - 1] : NULL;
}

// a new geometry on its output
static builder_geometry* builder_geometry_out(const builder_step* s) {
    builder_value* out = builder_out(s);
    if (!out) {
        builder_refuse(s, "its output isn't wired");
        return NULL;
    }
    builder_run* run = s->run;
    run->geometries = builder_room(run->geometries, run->geometries_count, &run->geometries_held, sizeof(builder_geometry*));
    builder_geometry* g = run->geometries[run->geometries_count++] = builder_new(1, sizeof(builder_geometry));
    *out = (builder_value) { .type = builder_is_geometry, .geometry = g };
    return g;
}

static builder_mesh* builder_mesh_out(const builder_step* s, builder_mesh mesh) {
    builder_value* out = builder_out(s);
    builder_run* run = s->run;
    if (!out) {
        builder_mesh_free(&mesh);
        builder_refuse(s, "its output isn't wired");
        return NULL;
    }
    run->meshes = builder_room(run->meshes, run->meshes_count, &run->meshes_held, sizeof(builder_mesh*));
    builder_mesh* m = run->meshes[run->meshes_count++] = builder_new(1, sizeof(builder_mesh));
    *m = mesh;
    *out = (builder_value) { .type = builder_is_mesh, .mesh = m };
    return m;
}

// its input to change: the same one if its output is that, else a copy on its output
static builder_geometry* builder_geometry_edit(const builder_step* s) {
    const builder_value* in = builder_in(s, zox_id(PinIn), builder_is_geometry);
    const builder_value* out = builder_out(s);
    if (!in || in == out) {
        return in ? in->geometry : NULL;
    }
    const builder_geometry* from = in->geometry;
    builder_geometry* g = builder_geometry_out(s);
    if (g) {
        builder_geometry_add(g, from);
    }
    return g;
}

static builder_mesh* builder_mesh_edit(const builder_step* s) {
    const builder_value* in = builder_in(s, zox_id(PinIn), builder_is_mesh);
    const byte same = in && in == builder_out(s) && !in->mesh->used;
    return !in ? NULL : same ? in->mesh : builder_mesh_out(s, builder_mesh_copy(in->mesh));
}

static builder_pick builder_pick_of(const builder_step* s) {
    return (builder_pick) { builder_byte(s, zox_id(PinFaces), builder_faces_all), builder_float(s, zox_id(PinAbove), -FLT_MAX), builder_float(s, zox_id(PinBelow), FLT_MAX),
        builder_float(s, zox_id(PinEvery), 0), builder_float(s, zox_id(PinChance), 0), builder_float(s, zox_id(PinRoll), 1), builder_float3(s, zox_id(PinLooking), float3_zero) };
}

// a node's place: its "by" transform if it has one, then its own at, turn and scale in it
static builder_place builder_place_of(const builder_step* s) {
    const float3 scale = builder_float3(s, zox_id(PinScale), float3_one);
    const builder_place own = { builder_float3(s, zox_id(PinPosition), float3_zero), builder_rotation(builder_float3(s, zox_id(PinTurn), float3_zero)), scale };
    const builder_value* by = builder_has_input(s, zox_id(PinBy)) ? builder_in(s, zox_id(PinBy), builder_is_transform) : NULL;
    return by ? builder_place_in(&by->place, &own) : own;
}

// whether it's metal, or has a gloss
static inline byte builder_shines(const builder_material* material) {
    return material->metal > 0 || material->rough < 1;
}

// a face's material: one of its run's, one on
static byte builder_material_add(const builder_step* s, const builder_material* material) {
    builder_run* run = s->run;
    if (builder_shines(material) && !material->texture) {
        builder_refuse(s, "what shines needs a texture");
    }
    for (int i = 0; i < run->materials_count; i++) {
        const builder_material* m = &run->materials[i];
        if (!memcmp(&m->fill, &material->fill, sizeof(color)) && m->texture == material->texture && m->like == material->like &&
            m->brightness == material->brightness && m->alpha == material->alpha && m->glow == material->glow &&
            m->metal == material->metal && m->rough == material->rough) {
            return i + 1;
        }
    }
    if (run->materials_count == UINT8_MAX) {
        builder_refuse(s, "a build has at most 255 materials");
        return 0;
    }
    run->materials = builder_room(run->materials, run->materials_count, &run->materials_held, sizeof(builder_material));
    run->materials[run->materials_count] = *material;
    return ++run->materials_count;
}
