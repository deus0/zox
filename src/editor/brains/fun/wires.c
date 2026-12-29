// what one neuron hears of another, a cluster's many links together
typedef struct {
    float weight;       // the heaviest link's
    float carries;      // what the loudest brings it now
    int index;          // which of the source's the heaviest is from
    int links;
} brain_wire_now;

static void brain_wire_add(ecs* world, brain_wire_now* wire, entity source, int index, float weight) {
    const float carries = neuron_signal(world, source, index) * weight;
    if (!wire->links++ || fabsf(weight) > fabsf(wire->weight)) {
        wire->weight = weight;
        wire->index = index;
    }
    wire->carries = fabsf(carries) > fabsf(wire->carries) ? carries : wire->carries;
}

static brain_wire_now brain_wire_heard(ecs* world, entity listener, entity source) {
    brain_wire_now wire = { 0 };
    const NeuronLinks* links = zox_get(listener, NeuronLinks);
    for (int i = 0; links && i < links->length; i++) {
        if (links->value[i].source == source) {
            brain_wire_add(world, &wire, source, links->value[i].index, links->value[i].weight);
        }
    }
    if (!zox_has(listener, Cluster)) {
        return wire;
    }
    const ClusterHears* hears = zox_get(listener, ClusterHears);
    const ClusterWeights* weights = zox_get(listener, ClusterWeights);
    const ClusterOutside* outside = zox_get(listener, ClusterOutside);
    const int own = zox_get(listener, ClusterEnds)->length;
    for (int i = 0; i < hears->length; i++) {
        const int from = (int) hears->value[i] - own;
        if (from >= 0 ? outside->value[from].source == source : listener == source) {
            brain_wire_add(world, &wire, source, from >= 0 ? outside->value[from].index : from + own, weights->value[i]);
        }
    }
    return wire;
}

static brain_wire_now brain_wire_steered(ecs* world, entity listener, entity source) {
    brain_wire_now wire = { 0 };
    const NeuronSteers* steers = zox_get(listener, NeuronSteers);
    for (int i = 0; steers && i < steers->length; i++) {
        if (steers->value[i].source == source) {
            brain_wire_add(world, &wire, source, steers->value[i].index, steers->value[i].weight);
        }
    }
    return wire;
}

static byte brain_wired(ecs* world, entity listener, entity source) {
    return brain_wire_heard(world, listener, source).links || brain_wire_steered(world, listener, source).links;
}
