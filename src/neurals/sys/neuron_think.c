// each small neuron adds up what those it hears said last frame, and says its own
void neuron_think_system(iter* it) {
    zox_sys_on_begin();
    const byte now = neural_now();
    const byte last = neural_last();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in_turn(frames);
    zox_sys_in(NeuronLinks);
    zox_sys_in(NeuronSense);
    zox_sys_in(NeuronBias);
    zox_sys_in(NeuronKind);
    zox_sys_in(NeuronHold);
    zox_sys_in(NeuronThreshold);
    zox_sys_in(NeuronSteered);
    zox_sys_out(NeuronSignal);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(NeuronLinks, links);
        zox_sys_o(NeuronSignal, signal);
        const neuron_settings settings = {
            .bias = NeuronBias_ ? NeuronBias_[i].value : 0,
            .hold = NeuronHold_ ? NeuronHold_[i].value : 0,
            .threshold = NeuronThreshold_ ? NeuronThreshold_[i].value : 0,
            .kind = NeuronKind_ ? NeuronKind_[i].value : neural_activation_linear,
        };
        float sum = NeuronSense_ ? NeuronSense_[i].value : 0;
        for (int j = 0; j < links->length; j++) {
            sum += neuron_signal(world, links->value[j].source, links->value[j].index) * links->value[j].weight;
        }
        signal->value[now] = neuron_say_steered(settings, sum, signal->value[last], NeuronSteered_ ? &NeuronSteered_[i] : NULL, frames);
    }
    zox_sys_on_end();
} zoxd_system(neuron_think_system);
