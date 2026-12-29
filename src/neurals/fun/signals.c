// the side of a signal written this frame, the other one's last frame's, finished and only read
static inline byte neural_now(void) {
    return zox_sys_turn(0, 2);
}

static inline byte neural_last(void) {
    return !neural_now();
}

// what a small neuron, or one of a cluster's, said on a side, 0 once it's gone
float neuron_signal_on(ecs* world, entity e, int index, byte side) {
    if (!zox_alive(e)) {
        return 0;
    }
    const NeuronSignal* signal = zox_get(e, NeuronSignal);
    if (signal) {
        return signal->value[side];
    }
    const ClusterEnds* ends = zox_get(e, ClusterEnds);
    const ClusterSignals* signals = zox_get(e, ClusterSignals);
    return ends && index < ends->length ? signals->value[side * (signals->length / 2) + index] : 0;
}

// what it last said
float neuron_signal(ecs* world, entity e, int index) {
    return neuron_signal_on(world, e, index, neural_last());
}

// how loud a cluster called last frame, 0 it didn't, -1 one that always runs
static inline float cluster_called(ecs* world, entity e) {
    const ClusterCall* call = zox_get(e, ClusterCall);
    return call ? call->value[neural_last()] : -1;
}
