// what a neuron says, by what it adds up and what it said last, [frames] ago
static inline float neuron_say(neuron_settings settings, double sum, float before, int frames) {
    const float heard = neural_bounded_activation((sum + settings.bias) * neural_added(settings.hold, frames) +
        (double) neural_left(settings.hold, frames) * before);
    const float value = neural_nonlinearity(heard, settings.kind);
    return fabsf(value) < settings.threshold ? 0 : value;
}
