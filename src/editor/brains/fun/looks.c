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
static void brain_footing_dot(TextureData* pixels, int2 size, float2 at, color tint) {
    for (int x = -1; x <= 1; x++) for (int y = -1; y <= 1; y++) {
        const int2 by = { size.x / 2 + (int) roundf(at.x) + x, size.y / 2 + (int) roundf(at.y) + y };
        if (by.x >= 0 && by.y >= 0 && by.x < size.x && by.y < size.y) {
            pixels->value[by.y * size.x + by.x] = tint;
        }
    }
}

// its pendulum from above: how far its feet reach, where they press (blue), its centre (orange) and where that would come to rest (white).
//  0 without one
static byte brain_footing_draw(ecs* world, entity brain, TextureData* pixels, int2 size) {
    if (!zox_alive(brain) || !zox_has(brain, Pendulum)) {
        return 0;
    }
    const pendulum* p = &zox_get(brain, Pendulum)->value;
    const float2 feet = pendulum_feet(p);
    const float metre = (size.x / 2 - 4) / feet.x;
    const int2 reach = { size.x / 2 - 4, (int) roundf(feet.y * metre) };
    for (int i = 0; i < pixels->length; i++) {
        const int x = abs(i % size.x - size.x / 2), y = abs(i / size.x - size.y / 2);
        const byte edge = (x == reach.x && y <= reach.y) || (y == reach.y && x <= reach.x);
        pixels->value[i] = edge ? brain_color_edge : brain_color_quiet;
    }
    brain_footing_dot(pixels, size, float2_multiply_float(p->press, metre), brain_color_under);
    brain_footing_dot(pixels, size, float2_multiply_float(pendulum_rests(p), metre), brain_color_picked);
    brain_footing_dot(pixels, size, float2_multiply_float(p->tip, metre), brain_color_over);
    return 1;
}

