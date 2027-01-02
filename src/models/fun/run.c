// a model's run (ModelRun, sys/stack.c): its own values (its model's variables, as a process's: nodes'
//  node_variable_own), its own boxes of create shape nodes, its size
#define model_run_has_range 1
#define model_run_has_dark 2

// a palette node's range and dark (fun/block.c), for the nodes after
static inline void model_run_range(ModelRun* run, byte2 range) {
    run->range = range;
    run->palette |= model_run_has_range;
}

static inline void model_run_dark(ModelRun* run, byte dark) {
    run->dark = dark;
    run->palette |= model_run_has_dark;
}

// model's variable name for its graph's runs: its own, else graph's; 0 if neither has it
entity model_run_value(ecs* world, entity model, entity graph, const char* name) {
    const entity own = find_node_variable(world, model, name);
    return own ? own : find_node_variable(world, graph, name);
}

// model's own value of graph's variable name, of type (its value component: Byte3Value), made the first time (a
//  child, deleted with it): its graph's runs on it read it in place of the graph's; once per name in a system
void model_run_set(ecs* world, entity model, entity graph, const char* name, entity type, StackData value) {
    const uint size = zox_id_size(type);
    if (!size || size > sizeof(StackData)) {
        zox_loge("[model_run_set] [%s]'s [%s] isn't a value type", zox_getn(model), name);
        return;
    }
    zox_set_id_bytes(node_variable_own(world, model, graph, name), type, size, &value);
}

// from's own colours of graph's variables, to's too
void model_run_copy_colors(ecs* world, entity from, entity to, entity graph) {
    zox_each_child(world, from, zox_id(NodeVariable), value) {
        if (zox_has(value, ColorValue)) {
            model_run_set(world, to, graph, zox_get(value, ZoxName)->value, zox_id(ColorValue), (StackData) { .c = zox_getv(value, ColorValue) });
        }
    }
}

// model's own values set before its graph's variables could be found (both made in one merge: a realm's items) linked to
//  them by their names, once as its run begins; 1 if any was: it reads them from the next merge
static byte model_run_link(ecs* world, entity model, entity graph) {
    entity_array_d* values = zox_children_collect(world, model, zox_id(NodeVariable));      // linking moves them
    byte linked = 0;
    for (size_t i = 0; i < values->size; i++) {
        const entity value = values->data[i];
        const ZoxName* name = zox_get(value, ZoxName);
        const entity variable = name && !zox_get_link(world, value, VariableLink) ?
            find_node_variable(world, graph, name->value) : 0;
        if (variable) {
            zox_link(world, value, VariableLink, variable);
            linked = 1;
        }
    }
    dispose_entity_array_d(values);
    return linked;
}

// run on model begun: its size its model's or graph's "size" variable's, found once by its name (its interface), not
//  as nodes read it
void model_run_begin(ecs* world, entity model, ModelRun* run) {
    const entity size = model_run_value(world, model, run->graph, "size");
    if (size && zox_has(size, Byte3Value)) {
        run->size = zox_getv(size, Byte3Value);
        run->sized = 1;
    }
}

// its size (a size node's box, else its "size" variable's): nodes scale their shapes to it, zero unscaled
byte3 model_run_size(const ModelRun* run) {
    return run->sized ? run->size : byte3_zero;
}

// a step's byte input, 0 without one
byte model_byte_input(const StackRun* s, entity role) {
    const byte* value = stack_input(s, role, zox_id(ByteValue));
    return value ? *value : 0;
}

// a step's number, 0 without one
static inline float limb_pin(const StackRun* s, entity role) {
    const float* value = stack_input(s, role, zox_id(FloatValue));
    return value ? *value : 0;
}

// A create-shape node publishes its box in the run, independent of the graph.
static const ModelRunShape* model_run_shape(ecs* world, entity model, entity source) {
    const ModelRunShapes* shapes = source && model && zox_has(model, ModelRunShapes) ?
        zox_get(model, ModelRunShapes) : NULL;
    for (int i = 0; shapes && i < shapes->length; i++) {
        if (shapes->value[i].pin == source) {
            return &shapes->value[i];
        }
    }
    return NULL;
}

// the box of a step's "shape" input (its bounds, a union's all of them), scaled to the run's size as a paint's or
//  sprinkle's: 0 if it has none
byte model_node_box(ecs* world, const ModelRun* run, const StackRun* s, byte3* position, byte3* size) {
    const entity source = stack_input_source(s, zox_id(PinShape));
    const ModelRunShape* local = model_run_shape(world, s->own, source);
    if (local) {
        *position = local->position;
        *size = local->size;
    } else {
        const entity shape = source ? zox_get_link(world, source, ValueLink) : 0;
        if (!zox_valid(shape)) {
            return 0;
        }
        const Shape3Bounds bounds = shape3_bounds(world, shape);
        if (bounds.upper.x < bounds.lower.x) {
            return 0;
        }
        *position = (byte3) { bounds.lower.x, bounds.lower.y, bounds.lower.z };
        *size = (byte3) { bounds.upper.x - bounds.lower.x, bounds.upper.y - bounds.lower.y, bounds.upper.z - bounds.lower.z };
    }
    const byte3 scale = model_run_size(run);
    if (!byte3_equals(scale, byte3_zero)) {
        scale_node_transform(scale, position, size);
    }
    return 1;
}
