// what a neuron says, by what it adds up and what it said last
static inline float neuron_say(neuron_settings settings, double sum, float before) {
    const float heard = neural_bounded_activation(sum + settings.bias + (double) settings.hold * before);
    const float value = neural_nonlinearity(heard, settings.kind);
    return fabsf(value) < settings.threshold ? 0 : value;
}
