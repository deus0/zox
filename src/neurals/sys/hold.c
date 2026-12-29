void neuron_hold_system(iter* it) {
    zox_sys_on_begin();
    const byte now = neural_now();
    zox_sys_begin();
    zox_sys_out(NeuronSignal);
    zox_sys_out(ClusterSignals);
    zox_sys_out(NeuronOwed);
    zox_sys_out(ClusterCall);
    zox_sys_out(BrainRewarded);
    for (int i = 0; i < it->count; i++) {
        if (NeuronSignal_) {
            neural_keep(NeuronSignal_[i].value, 1, now);
        }
        if (ClusterSignals_) {
            neural_keep(ClusterSignals_[i].value, ClusterSignals_[i].length / 2, now);
        }
        if (NeuronOwed_) {
            neural_keep(NeuronOwed_[i].value, NeuronOwed_[i].length / 2, now);
        }
        if (ClusterCall_) {
            neural_keep(ClusterCall_[i].value, 1, now);
        }
        if (BrainRewarded_) {
            neural_keep(BrainRewarded_[i].value, 1, now);
        }
    }
    zox_sys_on_end();
} zoxd_system(neuron_hold_system);

// a brain that's let go for some frames, each counted as it runs
void brain_step_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(BrainSteps);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (--BrainSteps_[i].value <= 0) {
            zox_remove(e, BrainSteps);
            brain_hold(world, e, 1);
        }
    }
    zox_sys_on_end();
} zoxd_system(brain_step_system);
