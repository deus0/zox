// each cluster fetches what it hears from outside, then its neurons add up what was said last frame and say their own, in one batch
void cluster_think_system(iter* it) {
    zox_sys_on_begin();
    const byte now = neural_now();
    const byte last = neural_last();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in_turn(frames);
    zox_sys_in(ClusterEnds);
    zox_sys_in(ClusterHears);
    zox_sys_in(ClusterWeights);
    zox_sys_in(ClusterOutside);
    zox_sys_in(ClusterSettings);
    zox_sys_in(NeuronSteered);
    zox_sys_out(ClusterSignals);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(ClusterEnds, ends);
        zox_sys_i(ClusterHears, hears);
        zox_sys_i(ClusterWeights, weights);
        zox_sys_i(ClusterOutside, outside);
        zox_sys_o(ClusterSignals, signals);
        const neuron_settings* settings = ClusterSettings_ ? ClusterSettings_[i].value : NULL;
        const NeuronSteered* by = NeuronSteered_ ? &NeuronSteered_[i] : NULL;
        float* heard = signals->value + last * (signals->length / 2);
        float* said = signals->value + now * (signals->length / 2);
        for (int j = 0; j < outside->length; j++) {
            heard[ends->length + j] = neuron_signal(world, outside->value[j].source, outside->value[j].index);
        }
        int link = 0;
        for (int j = 0; j < ends->length; j++) {
            float sum = 0;
            for (; link < ends->value[j]; link++) {
                sum += heard[hears->value[link]] * weights->value[link];
            }
            said[j] = settings || by ? neuron_say_steered(settings ? settings[j] : (neuron_settings) { 0 }, sum, heard[j], by, frames)
                : neural_bounded_activation(sum);
        }
    }
    zox_sys_on_end();
} zoxd_system(cluster_think_system);
