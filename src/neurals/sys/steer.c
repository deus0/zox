// how far each is turned, by what those that steer it said last frame
void neuron_steer_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in_turn(frames);
    zox_sys_in(NeuronSteers);
    zox_sys_out(NeuronSteered);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(NeuronSteers, steers);
        zox_sys_o(NeuronSteered, steered);
        memset(steered->value, 0, sizeof(steered->value));
        for (int j = 0; j < steers->length; j++) {
            const neuron_steering by = steers->value[j];
            steered->value[by.what] += neuron_signal(world, by.source, by.index) * by.weight;
        }
    }
    zox_sys_on_end();
} zoxd_system(neuron_steer_system);
