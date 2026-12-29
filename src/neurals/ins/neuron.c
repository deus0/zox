// it goes by its brain's pace. One with a rate from its prefab has its brain settle to it
static void spawned_in_pace(ecs* world, entity e, entity prefab, entity brain) {
    zox_set_link(world, e, NeuronPace, zox_valid(brain) ? zox_get_link(world, brain, NeuronPace) : 0);
    if (brain && neural_rate(world, prefab)) {
        brain_settle(world, brain);
    }
}

entity spawn_brain(ecs* world, entity prefab) {
    zox_instance(prefab);
    zox_name("brain");
    if (neural_rate(world, prefab)) {
        brain_settle(world, e);
    }
    return e;
}

entity spawn_neuron(ecs* world, entity prefab, entity brain) {
    zox_instance(prefab);
    zox_name("neuron");
    zox_set_parent_non_fragment(world, e, brain);
    zox_add(e, FindListeners);
    spawned_in_pace(world, e, prefab, brain);
    return e;
}

// its neurons come with its wiring (cluster_wire), all from a prefab with it set share their weights till they learn
entity spawn_cluster(ecs* world, entity prefab, entity brain) {
    zox_instance(prefab);
    zox_name("cluster");
    zox_set_parent_non_fragment(world, e, brain);
    zox_add(e, FindListeners);
    spawned_in_pace(world, e, prefab, brain);
    return e;
}

entity spawn_grown_neuron(ecs* world, entity brain, float bias, NeuronLinks links) {
    const entity e = spawn_neuron(world, prefab_neuron, brain);
    zox_add(e, NeuronGrown);
    zox_setv(e, NeuronKind, neural_activation_tanh);
    zox_setv(e, NeuronBias, bias);
    zox_set_ptr(e, NeuronLinks, links);
    return e;
}
