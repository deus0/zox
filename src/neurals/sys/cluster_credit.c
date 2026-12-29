// the same for a cluster's neurons in one batch. What they owe each other is in the same row as what they owe those outside
void cluster_credit_system(iter* it) {
    zox_sys_on_begin();
    const byte now = neural_now();
    const byte last = neural_last();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in_turn(frames);
    zox_sys_in(ClusterEnds);
    zox_sys_in(ClusterHears);
    zox_sys_in(ClusterWeights);
    zox_sys_in(ClusterSignals);
    zox_sys_in(NeuronListeners);
    zox_sys_in(ClusterSettings);
    zox_sys_in(NeuronSteered);
    zox_sys_out(NeuronTraces);
    zox_sys_out(NeuronOwed);
    neural_teacher teacher = { 0 };
    for (int i = 0; i < it->count; i++) {
        neural_find_teacher(world, it->entities[i], &teacher);
        if (!teacher.learns) {
            continue;
        }
        zox_sys_i(ClusterEnds, ends);
        zox_sys_i(ClusterHears, hears);
        zox_sys_i(ClusterWeights, weights);
        zox_sys_i(ClusterSignals, signals);
        zox_sys_i(NeuronListeners, listeners);
        zox_sys_o(NeuronTraces, traces);
        zox_sys_o(NeuronOwed, owed);
        const neuron_settings* settings = ClusterSettings_ ? ClusterSettings_[i].value : NULL;
        const NeuronSteered* by = NeuronSteered_ ? &NeuronSteered_[i] : NULL;
        const int side = signals->length / 2;
        if (traces->length != weights->length || owed->length != signals->length) {
            continue;
        }
        const float* said = signals->value + last * side;
        float* credits = owed->value + last * side;
        float* owes = owed->value + now * side;
        for (int j = 0; j < listeners->length; j++) {
            credits[listeners->value[j].index] += neuron_owed(world, &listeners->value[j]);
        }
        memset(owes, 0, side * sizeof(float));
        const float left = neural_left(teacher.fade, frames);
        const float added = neural_added(teacher.fade, frames);
        int link = 0;
        for (int j = 0; j < ends->length; j++) {
            const float credit = neuron_credit(credits[j], settings ? neuron_slope_steered(said[j], settings[j].threshold, settings[j].kind, by)
                : neuron_slope_steered(said[j], 0, neural_activation_linear, by));
            for (; link < ends->value[j]; link++) {
                traces->value[link] = neuron_trace(traces->value[link], left, added, credit, said[hears->value[link]]);
                owes[hears->value[link]] += credit * weights->value[link];
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(cluster_credit_system);
