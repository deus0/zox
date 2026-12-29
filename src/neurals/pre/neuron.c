entity prefab_brain;
entity prefab_neuron;

// it hears its outputs (neuron_hear on the brain itself) and picks one of them. It learns once it has a NeuronRate
entity spawn_prefab_brain(ecs* world) {
    zox_prefab();
    zox_prefab_name("brain");
    zox_add(e, Brain);
    zox_add_ordered_children(e);
    zox_add(e, NeuronLinks);
    zox_add(e, NeuronOwed);
    zox_add(e, BrainChances);
    zox_setv(e, BrainAction, -1);
    zox_setv(e, BrainCurious, 0.05f);
    zox_setv(e, BrainReward, 0);
    zox_setv(e, BrainUsual, 0);
    zox_set(e, BrainRewarded, { { 0 } });
    zox_set(e, BrainLuck, { 0 });
    zox_setv(e, Rate, 4);
    zox_setv(e, Seed, 1);
    zox_setv(e, TraceFade, 0.8f);
    zox_setv(e, ClockTime, 0);
    zox_setv(e, ClockDelta, 0);
    return e;
}

entity spawn_prefab_neuron(ecs* world) {
    zox_prefab();
    zox_prefab_name("neuron");
    zox_add(e, Neuron);
    zox_set(e, NeuronSignal, { { 0 } });
    zox_add(e, NeuronLinks);
    zox_add(e, NeuronTraces);
    zox_add(e, NeuronOwed);
    zox_add(e, NeuronListeners);
    return e;
}
