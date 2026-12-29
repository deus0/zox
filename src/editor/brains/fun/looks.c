// a signal or a weight as a colour: orange over nothing, blue under, the more of it the brighter
static const color brain_color_quiet = { 30, 39, 51, 255 };
// what one wire fades to while a neuron it is not of is picked. Not by alpha: a line is drawn before what is behind it in a window
static const color brain_color_aside = { 17, 22, 31, 255 };
static const color brain_color_over = { 232, 126, 30, 255 };
static const color brain_color_under = { 48, 128, 240, 255 };
static const color brain_color_steers = { 176, 108, 235, 255 };
static const color brain_color_picked = { 255, 255, 255, 255 };
static const color brain_color_edge = { 62, 78, 96, 255 };

static inline color brain_color(float value) {
    return color_mix(value < 0 ? brain_color_under : brain_color_over, brain_color_quiet, fminf(1, fabsf(value)));
}

// a wire's: its sign its link's, bright by what it carries now
static color brain_wire_color(const brain_wire* wire, brain_wire_now now) {
    color tint = wire->steers ? brain_color_steers : now.weight < 0 ? brain_color_under : brain_color_over;
    tint = color_mix(tint, brain_color_quiet, 0.3f + 0.7f * fminf(1, fabsf(now.carries)));
    return wire->aside ? color_mix(tint, brain_color_aside, 0.15f) : tint;
}

static inline float brain_wire_thickness(float weight) {
    return 1 + 5 * fabsf(weight) / (1 + fabsf(weight));
}

// what's of one that's gone is dark
static color brain_neuron_color(ecs* world, entity e) {
    return zox_alive(e) && !zox_has(e, Cluster) ? brain_color(neuron_signal(world, e, 0)) : brain_color_quiet;
}

static byte brain_acts(ecs* world, entity e) {
    const entity brain = zox_alive(e) ? zox_get_parent(world, e) : 0;
    const int action = zox_valid(brain) && zox_has(brain, BrainAction) ? zox_getv(brain, BrainAction) : -1;
    return action >= 0 && brain_output(world, brain, e) == action;
}

static float brain_rewarded(ecs* world, entity brain) {
    return zox_get(brain, BrainRewarded)->value[neural_last()];
}

static brain_wire_now brain_wire_live(ecs* world, const brain_wire* wire) {
    return !zox_alive(wire->source) || !zox_alive(wire->listener) ? (brain_wire_now) { 0 } :
        wire->steers ? brain_wire_steered(world, wire->listener, wire->source) : brain_wire_heard(world, wire->listener, wire->source);
}

// each neuron of a cluster a pixel, dimmed while it rests. 0 if they're as they were
static byte brain_picture_draw(ecs* world, entity cluster, TextureData* pixels) {
    const int count = zox_alive(cluster) && zox_has(cluster, ClusterEnds) ? zox_get(cluster, ClusterEnds)->length : 0;
    const byte rests = count && zox_has(cluster, ClusterRests);
    byte changed = 0;
    for (int i = 0; i < pixels->length; i++) {
        color tint = i < count ? brain_color(neuron_signal(world, cluster, i)) : color_clear;
        tint = rests && i < count ? color_mix(tint, brain_color_quiet, 0.35f) : tint;
        changed |= !color_equal(tint, pixels->value[i]);
        pixels->value[i] = tint;
    }
    return changed;
}
