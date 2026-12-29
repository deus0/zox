static inline float neuron_steered(const NeuronSteered* by, neuron_steer what) {
    return by ? by->value[what] : 0;
}

static inline float neuron_steered_activity(const NeuronSteered* by) {
    return clampf(1 + neuron_steered(by, neuron_steer_activity), 0, 1);
}

static inline float neuron_steered_sense(const NeuronSteered* by) {
    return clampf(1 + neuron_steered(by, neuron_steer_sense), 0, 4);
}

static inline neuron_settings neuron_steered_settings(neuron_settings settings, const NeuronSteered* by) {
    settings.bias += neuron_steered(by, neuron_steer_excite);
    settings.threshold = clampf(settings.threshold + neuron_steered(by, neuron_steer_threshold), 0, neural_activation_limit);
    settings.hold = clampf(settings.hold + neuron_steered(by, neuron_steer_hold), 0, 1);
    return settings;
}

static inline float neuron_say_steered(neuron_settings settings, double sum, float before, const NeuronSteered* by, int frames) {
    return !by ? neuron_say(settings, sum, before, frames)
        : neuron_steered_activity(by) * neuron_say(neuron_steered_settings(settings, by), sum * neuron_steered_sense(by), before, frames);
}

static inline float neuron_slope_steered(float said, float threshold, neural_activation_kind kind, const NeuronSteered* by) {
    const float activity = neuron_steered_activity(by);
    return !by ? neuron_slope(said, threshold, kind) : !activity ? 0 : activity * neuron_steered_sense(by) *
        neuron_slope(said / activity, threshold + neuron_steered(by, neuron_steer_threshold), kind);
}

static inline float neuron_rate_steered(float rate, const NeuronSteered* by) {
    return by ? clampf(rate + neuron_steered(by, neuron_steer_rate), 0, 1) : rate;
}

static void neuron_set_steers(ecs* world, entity e, NeuronSteers* steers) {
    if (!steers->length) {
        zox_remove(e, NeuronSteers);
        zox_remove(e, NeuronSteered);
    } else {
        zox_set_ptr(e, NeuronSteers, *steers);
        if (!zox_has(e, NeuronSteered)) {
            zox_set(e, NeuronSteered, { { 0 } });
        }
    }
    dispose_NeuronSteers(steers);
}

// [source] steers [e] from the next frame, by [weight] of its signal. Again for a new weight, 0 not any more
//  - as with links, one change a neuron a frame from a system
void neuron_steer_by(ecs* world, entity e, entity source, int index, neuron_steer what, float weight) {
    const NeuronSteers* had = zox_get(e, NeuronSteers);
    NeuronSteers steers = { 0 };
    for (int i = 0; had && i < had->length; i++) {
        const neuron_steering by = had->value[i];
        if (by.source != source || by.index != index || by.what != what) {
            add_to_NeuronSteers(&steers, by);
        }
    }
    if (weight) {
        add_to_NeuronSteers(&steers, (neuron_steering) { source, index, weight, what });
    }
    neuron_set_steers(world, e, &steers);
}

static void neuron_steer_cut(ecs* world, entity e, entity source) {
    const NeuronSteers* had = zox_get(e, NeuronSteers);
    NeuronSteers steers = { 0 };
    for (int i = 0; had && i < had->length; i++) {
        if (had->value[i].source != source) {
            add_to_NeuronSteers(&steers, had->value[i]);
        }
    }
    if (had && steers.length < had->length) {
        neuron_set_steers(world, e, &steers);
    } else {
        dispose_NeuronSteers(&steers);
    }
}
