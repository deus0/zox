// each small neuron adds up what its listeners owed it last frame, has each link remember its part, and owes those it hears theirs
void neuron_credit_system(iter* it) {
    zox_sys_on_begin();
    const byte now = neural_now();
    const byte last = neural_last();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in_turn(frames);
    zox_sys_in(NeuronSignal);
    zox_sys_in(NeuronLinks);
    zox_sys_in(NeuronListeners);
    zox_sys_in(NeuronKind);
    zox_sys_in(NeuronThreshold);
    zox_sys_in(NeuronSteered);
    zox_sys_out(NeuronTraces);
    zox_sys_out(NeuronOwed);
    neural_teacher teacher = { 0 };
    for (int i = 0; i < it->count; i++) {
        neural_find_teacher(world, it->entities[i], &teacher);
        if (!teacher.learns) {
            continue;
        }
        zox_sys_i(NeuronLinks, links);
        zox_sys_i(NeuronListeners, listeners);
        zox_sys_o(NeuronTraces, traces);
        zox_sys_o(NeuronOwed, owed);
        if (traces->length != links->length || owed->length != links->length * 2) {
            continue;       // its links are new, sys/listeners.c gives it as many
        }
        const float left = neural_left(teacher.fade, frames);
        const float added = neural_added(teacher.fade, frames);
        float sum = 0;
        for (int j = 0; j < listeners->length; j++) {
            sum += neuron_owed(world, &listeners->value[j]);
        }
        const float credit = neuron_credit(sum, neuron_slope_steered(NeuronSignal_[i].value[last],
            NeuronThreshold_ ? NeuronThreshold_[i].value : 0, NeuronKind_ ? NeuronKind_[i].value : neural_activation_linear,
            NeuronSteered_ ? &NeuronSteered_[i] : NULL));
        for (int j = 0; j < links->length; j++) {
            const neuron_link link = links->value[j];
            const float heard = credit == 0 ? 0 : neuron_signal(world, link.source, link.index);
            traces->value[j] = neuron_trace(traces->value[j], left, added, credit, heard);
            owed->value[now * links->length + j] = credit * link.weight;
        }
    }
    zox_sys_on_end();
} zoxd_system(neuron_credit_system);
