// a reward moves each weight by its link's part in what was lately done
void neuron_learn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in_turn(frames);
    zox_sys_in(NeuronRate);
    zox_sys_in(NeuronTraces);
    zox_sys_in(NeuronSteered);
    zox_sys_out(NeuronLinks);
    neural_teacher teacher = { 0 };
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(NeuronTraces, traces);
        zox_sys_o(NeuronLinks, links);
        neural_find_teacher(world, it->entities[i], &teacher);
        const float step = teacher.reward * neuron_rate_steered(NeuronRate_ ? NeuronRate_[i].value : teacher.rate,
            NeuronSteered_ ? &NeuronSteered_[i] : NULL);
        for (int j = 0; step != 0 && j < int_min(links->length, traces->length); j++) {
            neural_learn(&links->value[j].weight, traces->value[j], step);
        }
    }
    zox_sys_on_end();
} zoxd_system(neuron_learn_system);

// a cluster's weights. One with a rate of its own learns when its brain gets a reward, not when it thinks
void cluster_learn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in_up(PaceBeat);
    zox_sys_in(ThinkRate);
    if (!ThinkRate_ && !neural_turn(up_PaceBeat)) {
        zox_sys_on_end();
        return;
    }
    zox_sys_in(NeuronRate);
    zox_sys_in(NeuronTraces);
    zox_sys_in(NeuronSteered);
    zox_sys_out(ClusterWeights);
    neural_teacher teacher = { 0 };
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(NeuronTraces, traces);
        zox_sys_o(ClusterWeights, weights);
        neural_find_teacher(world, it->entities[i], &teacher);
        if (ThinkRate_ && !neural_brain_turn(world, teacher.brain)) {
            continue;
        }
        const float step = teacher.reward * neuron_rate_steered(NeuronRate_ ? NeuronRate_[i].value : teacher.rate,
            NeuronSteered_ ? &NeuronSteered_[i] : NULL);
        if (step != 0) {
            own_ClusterWeights(weights);
        }
        for (int j = 0; step != 0 && j < int_min(weights->length, traces->length); j++) {
            neural_learn(&weights->value[j], traces->value[j], step);
        }
    }
    zox_sys_on_end();
} zoxd_system(cluster_learn_system);
