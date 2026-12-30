// a graph's values worked out as it runs (their nodes: com/_.c), each into its variable's place in the run's own

typedef struct {
    entity flow;        // its node, 0 for the first there is
    float turn;         // how far through it, 0 to 1
    entity at;          // the flow its node before was of: another's waves are left as they were
} TextureFlowRun;

// by the texture's seed and its own name: a line put before it changes nothing
static uint texture_value_seed(const StackRun* run, entity variable) {
    ecs* world = run->world;
    return (uint) seed_of(texture_input_int(run, zox_id(PinSeed), 0), zox_get(variable, ZoxName)->value, 0);
}

#define texture_pick_near 120      // of 765, red, green and blue: less is alike

static int texture_color_far(color a, color b) {
    return abs(a.r - b.r) + abs(a.g - b.g) + abs(a.b - b.b);
}

static color texture_value_pick(const StackRun* run, uint seed) {
    ecs* world = run->world;
    color colors[node_step_inputs] = { color_white };
    int count = 0;
    for (byte i = 0; i < run->step->count; i++) {
        const color* c = zox_has_id(run->step->inputs[i].pin, zox_id(PinColor)) ? stack_input_of(run, &run->step->inputs[i], zox_id(ColorValue)) : NULL;
        if (c) {
            colors[count++] = *c;
        }
    }
    const color* like = stack_input(run, zox_id(PinLike), zox_id(ColorValue));
    if (like) {
        int nearest = 0;
        for (int i = 1; i < count; i++) {
            nearest = texture_color_far(colors[i], *like) < texture_color_far(colors[nearest], *like) ? i : nearest;
        }
        const color is = colors[nearest];
        const float lean = texture_input_float(run, zox_id(PinAmount), 0);      // and on towards it, for a realm with none near
        return (color) { (byte) (is.r + (like->r - is.r) * lean), (byte) (is.g + (like->g - is.g) * lean), (byte) (is.b + (like->b - is.b) * lean), is.a };
    }
    // those like the one it is to stand out from left out, if any are left
    const color* unlike = stack_input(run, zox_id(PinOf), zox_id(ColorValue));
    int far = 0;
    for (int i = 0; unlike && i < count; i++) {
        const color c = colors[i];
        if (texture_color_far(c, *unlike) > texture_pick_near) {
            colors[i] = colors[far];
            colors[far++] = c;
        }
    }
    count = far ? far : count;
    return colors[seed_range(seed, 0, int_max(1, count))];
}

// run's step's value into slots, 0 if it isn't a value's
static byte texture_value_step(const StackRun* run, StackSlot* slots, TextureFlowRun* flow) {
    ecs* world = run->world;
    const entity node = run->step->node;
    if (zox_has(node, TextureFlowNode)) {
        flow->at = node;
        flow->flow = flow->flow ? flow->flow : node;
        return 1;
    }
    const byte joints = zox_has(node, TextureJointNode) || zox_has(node, TextureKneeNode);
    const byte waves = zox_has(node, TextureWaveNode), beats = zox_has(node, TextureBeatNode);
    const byte rolls = zox_has(node, TextureRollNode), swatches = zox_has(node, TextureSwatchNode);
    if (!joints && !waves && !beats && !rolls && !swatches && !zox_has(node, TexturePickNode)) {
        return 0;
    }
    if ((joints || waves || beats) && flow->at && flow->at != flow->flow) {
        return 1;
    }
    const entity variable = stack_input_source(run, zox_id(PinOut));
    const byte place = graph_stack_variable(run->stack, variable);
    if (run->outer && swatches && place && slots[place - 1].set) {
        return 1;       // the graph it's in says which colour (sys/sub.c)
    }
    StackData value = { 0 };
    if (joints) {       // which step says where it is (sys/curve.c reads it at any moment), one on: 0 is none
        value.i = (int) (run->step - run->stack->steps) + 1;
    } else if (waves) {
        const float turn = flow->turn * texture_input_float(run, zox_id(PinB), 1) + texture_input_float(run, zox_id(PinA), 0);
        value.f = texture_input_float(run, zox_id(PinC), 0) + texture_input_float(run, zox_id(PinAmount), 0) * sinf(turn * 2 * (float) M_PI);
    } else if (beats) {
        value.b = flow->turn >= texture_input_float(run, zox_id(PinA), 0) && flow->turn < texture_input_float(run, zox_id(PinB), 1);
    } else if (rolls) {
        value.b = texture_value_seed(run, variable) % 100 < texture_input_float(run, zox_id(PinA), 50);
    } else if (swatches) {
        value.c = texture_input_color(run, zox_id(PinColor), color_white);
    } else {
        value.c = texture_value_pick(run, texture_value_seed(run, variable));
    }
    stack_slot_set(run->stack, slots, variable, value);
    return 1;
}

// the realm's colours for the picks graph names
static void texture_stack_picks(ecs* world, entity e, const GraphStack* stack, StackSlot* slots) {
    const entity realm = zox_get_link(world, e, TextureColorsLink);
    for (byte i = 0; realm && i < stack->variables_count; i++) {
        const entity pick = zox_get_link(world, stack->variables[i], ValueLink);
        if (pick && zox_has(pick, ColorPick)) {
            slots[i] = (StackSlot) { { .c = find_color_like(world, realm, pick, color_white) }, 1 };
        }
    }
}
