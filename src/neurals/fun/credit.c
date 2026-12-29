#define neural_credit_limit 1.0f
#define neural_weight_limit 8.0f

// how much more a neuron would say for a little more heard
static inline float neuron_slope(float said, float threshold, neural_activation_kind kind) {
    return said == 0 && (threshold > 0 || kind == neural_activation_relu) ? 0
        : fabsf(said) >= neural_activation_limit ? 0 : neural_nonlinearity_slope(said, kind);
}

static inline float neuron_credit(float owed, float slope) {
    return clampf(owed * slope, -neural_credit_limit, neural_credit_limit);
}

// [left] of it and [added] to it since it last did (neural_left, neural_added)
static inline float neuron_trace(float trace, float left, float added, float credit, float heard) {
    return clampf(trace * left + added * credit * heard, -neural_activation_limit, neural_activation_limit);
}

// what a listener owed it last frame
static inline float neuron_owed(ecs* world, const neuron_listener* by) {
    const NeuronOwed* owed = zox_alive(by->listener) ? zox_get(by->listener, NeuronOwed) : NULL;
    return owed && by->link < owed->length / 2 ? owed->value[neural_last() * (owed->length / 2) + by->link] : 0;
}

static void neural_learn(float* weight, float trace, float step) {
    *weight = clampf(*weight + step * trace, -neural_weight_limit, neural_weight_limit);
}
