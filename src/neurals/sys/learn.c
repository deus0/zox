// a reward moves each weight by its link's part in what was lately done
void neuron_learn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NeuronRate);
    zox_sys_in(NeuronTraces);
    zox_sys_out(NeuronLinks);
    neural_teacher teacher = { 0 };
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(NeuronTraces, traces);
        zox_sys_o(NeuronLinks, links);
        neural_find_teacher(world, it->entities[i], &teacher);
        const float step = teacher.reward * (NeuronRate_ ? NeuronRate_[i].value : teacher.rate);
        for (int j = 0; step != 0 && j < links->length; j++) {
            neural_learn(&links->value[j].weight, traces->value[j], step);
        }
    }
    zox_sys_on_end();
} zoxd_system(neuron_learn_system);

void cluster_learn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NeuronRate);
    zox_sys_in(NeuronTraces);
    zox_sys_out(ClusterWeights);
    neural_teacher teacher = { 0 };
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(NeuronTraces, traces);
        zox_sys_o(ClusterWeights, weights);
        neural_find_teacher(world, it->entities[i], &teacher);
        const float step = teacher.reward * (NeuronRate_ ? NeuronRate_[i].value : teacher.rate);
        for (int j = 0; step != 0 && j < weights->length; j++) {
            neural_learn(&weights->value[j], traces->value[j], step);
        }
    }
    zox_sys_on_end();
} zoxd_system(cluster_learn_system);
