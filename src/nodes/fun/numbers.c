// Number nodes: each kind a function of three numbers at most, on its tag (NodeNumber), the same in a graph as in a sum of its file (io/sums.c)
//  - a graph with them (its NodeLine's numbers) runs them in its order, each onto a wire that any number input after it reads (node_number_step)
//  - over 0 it is 0: none of them, nothing between them. Turns are in degrees
static double node_number(double a, double b, double c) {
    (void) b, (void) c;
    return a;
}

static double node_add(double a, double b, double c) {
    (void) c;
    return a + b;
}

static double node_subtract(double a, double b, double c) {
    (void) c;
    return a - b;
}

static double node_multiply(double a, double b, double c) {
    (void) c;
    return a * b;
}

static double node_divide(double a, double b, double c) {
    (void) c;
    return b != 0 ? a / b : 0;
}

// what's left of a after all the whole b's in it
static double node_rest(double a, double b, double c) {
    (void) c;
    return b != 0 ? a - floor(a / b) * b : 0;
}

static double node_least(double a, double b, double c) {
    (void) c;
    return a < b ? a : b;
}

static double node_most(double a, double b, double c) {
    (void) c;
    return a > b ? a : b;
}

static double node_less(double a, double b, double c) {
    (void) c;
    return a < b;
}

static double node_floor(double a, double b, double c) {
    (void) b, (void) c;
    return floor(a + 1e-6);     // 2.9999999 is 3, worked out
}

static double node_round(double a, double b, double c) {
    (void) b, (void) c;
    return floor(a + 0.5);
}

static double node_root(double a, double b, double c) {
    (void) b, (void) c;
    return a > 0 ? sqrt(a) : 0;
}

static double node_sin(double a, double b, double c) {
    (void) b, (void) c;
    return sin(a * M_PI / 180);
}

static double node_cos(double a, double b, double c) {
    (void) b, (void) c;
    return cos(a * M_PI / 180);
}

// from a to b, part of the way
static double node_mix(double a, double b, double part) {
    return a + (b - a) * part;
}

// one or the other, by whether is isn't 0
static double node_pick(double is, double then, double otherwise) {
    return is != 0 ? then : otherwise;
}

// between two by a seed, always the same for one
static double node_random(double seed, double low, double high) {
    const uint roll = position_seed((uint) (long long) floor(seed), (int3) { (int) lround((seed - floor(seed)) * 100000), 7, 13 });
    return low + (high - low) * (seed_rand(roll) % 100001) / 100000.0;
}

// what's on the wires of a node of another file's graph, given to that one's variables they're linked to (GivenLink), in its slots
void node_values_given(const StackRun* run, const GraphStack* stack, StackSlot* slots) {
    ecs* world = run->world;
    StackInput inputs[node_variables_max];
    const int count = stack_inputs(run, zox_id(PinValue), inputs, node_variables_max);
    for (int i = 0; i < count; i++) {
        const byte vector = inputs[i].variable && zox_has(inputs[i].source, Float3Value);
        const entity variable = inputs[i].variable ? zox_get_link(world, inputs[i].pin, GivenLink) : 0;
        const void* value = variable ? stack_input_of(run, &inputs[i], vector ? zox_id(Float3Value) : zox_id(FloatValue)) : NULL;
        if (value) {
            stack_slot_set(stack, slots, variable, vector ? (StackData) { .f3 = *(const float3*) value } : (StackData) { .f = *(const float*) value });
        }
    }
}

static float node_number_in(const StackRun* run, entity role) {
    const FloatValue* value = stack_input(run, role, zox_id(FloatValue));
    return value ? value->value : 0;
}

// run's step worked out if it's one of these, into slots (its stack's variables_count of them, its run's own values): 0 it isn't
byte node_number_step(const StackRun* run, StackSlot* slots) {
    ecs* world = run->world;
    const entity node = run->step->node, kind = node_kind(world, node);
    if (!kind || !zox_has(kind, NodeNumber)) {
        return 0;
    }
    const float3 in = { node_number_in(run, zox_id(PinA)), node_number_in(run, zox_id(PinB)), node_number_in(run, zox_id(PinC)) };
    const entity pin = find_node_pin(world, node, zox_id(NodeOutput), zox_id(PinOut));
    const NodeWork* work = zox_get(kind, NodeNumber)->work;
    // a vector is all three, not worked out
    const StackData value = work ? (StackData) { .f = work(in.x, in.y, in.z) } : (StackData) { .f3 = in };
    if (pin) {
        stack_slot_set(run->stack, slots, zox_get_link(world, pin, VariableLink), value);
    }
    return 1;
}
