// what the node graph window asks of a brain: is it one, where it starts, who's next and what they're called
byte brain_view_part(ecs* world, entity e) {
    return zox_has(e, Neuron) || zox_has(e, Cluster);
}

// its senses first, then any other that hears nothing
void brain_view_starts(ecs* world, entity brain, entity_array_d* starts) {
    const ordered_children all = zox_get_ordered_children(world, brain);
    for (int senses = 1; senses >= 0; senses--) {
        for (int i = 0; i < all.length; i++) {
            const entity e = all.value[i];
            const NeuronLinks* links = zox_get(e, NeuronLinks);
            const ClusterOutside* outside = zox_get(e, ClusterOutside);
            const byte deaf = (!links || !links->length) && (!outside || !outside->length);
            if (senses ? zox_has(e, NeuronSense) : deaf && !zox_has(e, NeuronSense)) {
                entity_array_d_add(starts, e);
            }
        }
    }
}

// those that hear it or are steered by it, but itself
void brain_view_next(ecs* world, entity brain, entity e, entity_array_d* next) {
    const ordered_children all = zox_get_ordered_children(world, brain);
    for (int i = 0; i < all.length; i++) {
        if (all.value[i] != e && brain_wired(world, all.value[i], e)) {
            entity_array_d_add(next, all.value[i]);
        }
    }
}

// the ones no sense reaches
void brain_view_loose(ecs* world, entity brain, entity_array_d* loose) {
    const ordered_children all = zox_get_ordered_children(world, brain);
    for (int i = 0; i < all.length; i++) {
        entity_array_d_add(loose, all.value[i]);
    }
}

// which of the brain's actions it is, -1 none
static int brain_output(ecs* world, entity brain, entity e) {
    const NeuronLinks* outputs = zox_get(brain, NeuronLinks);
    for (int i = 0; i < outputs->length; i++) {
        if (outputs->value[i].source == e) {
            return outputs->length == 1 ? 1 : i;    // one alone is a no or a yes
        }
    }
    return -1;
}

static int brain_view_number(ecs* world, entity e) {
    const entity brain = zox_get_parent(world, e);
    const BrainNumbers* numbers = zox_valid(brain) ? zox_get(brain, BrainNumbers) : NULL;
    return numbers ? brain_number_of(numbers, e) : -1;
}

static void brain_view_what(ecs* world, entity e, char* what, uint size) {
    const int output = brain_output(world, zox_get_parent(world, e), e);
    const byte kind = zox_has(e, NeuronKind) ? zox_getv(e, NeuronKind) : neural_activation_linear;
    if (zox_has(e, Cluster)) {
        snprintf(what, size, "%i neurons", zox_get(e, ClusterEnds)->length);
    } else if (output >= 0) {
        snprintf(what, size, "action %i", output);
    } else {
        snprintf(what, size, "%s", zox_has(e, NeuronSense) ? "sense" : neural_kind_names[kind]);
    }
}

// its number, as in the brain's text, and what it is
void brain_view_label(ecs* world, entity e, char* label, uint size) {
    char what[24];
    brain_view_what(world, e, what, sizeof(what));
    snprintf(label, size, "%i  %s", brain_view_number(world, e), what);
}

static uint brain_shape_add(uint shape, uint64_t value) {
    return (shape ^ (uint) (value ^ value >> 32)) * 16777619u;
}

// a number that's another once its neurons, their links or what they are change, but not how much of anything
static uint brain_shape(ecs* world, entity brain) {
    const ordered_children all = zox_get_ordered_children(world, brain);
    uint shape = brain_shape_add(2166136261u, zox_has(brain, NeuronHeld));
    for (int i = -1; i < all.length; i++) {
        const entity e = i < 0 ? brain : all.value[i];
        const NeuronLinks* links = zox_get(e, NeuronLinks);
        const ClusterOutside* outside = zox_get(e, ClusterOutside);
        const NeuronSteers* steers = zox_get(e, NeuronSteers);
        shape = brain_shape_add(shape, e);
        shape = brain_shape_add(shape, zox_has(e, NeuronKind) ? zox_getv(e, NeuronKind) : 0);
        shape = brain_shape_add(shape, zox_has(e, NeuronSense));
        for (int j = 0; links && j < links->length; j++) {
            shape = brain_shape_add(brain_shape_add(shape, links->value[j].source), links->value[j].index);
        }
        for (int j = 0; outside && j < outside->length; j++) {
            shape = brain_shape_add(shape, outside->value[j].source);
        }
        for (int j = 0; steers && j < steers->length; j++) {
            shape = brain_shape_add(brain_shape_add(shape, steers->value[j].source), steers->value[j].what);
        }
    }
    return shape;
}
