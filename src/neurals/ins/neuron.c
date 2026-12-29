entity spawn_brain(ecs* world, entity prefab) {
    zox_instance(prefab);
    zox_name("brain");
    return e;
}

entity spawn_neuron(ecs* world, entity prefab, entity brain) {
    zox_instance(prefab);
    zox_name("neuron");
    zox_set_parent_non_fragment(world, e, brain);
    zox_add(e, FindListeners);
    zox_set_tag(e, NeuronHeld, zox_has(brain, NeuronHeld));
    return e;
}

// its neurons come with its wiring (cluster_wire), a prefab with it set gives each its own weights
entity spawn_cluster(ecs* world, entity prefab, entity brain) {
    zox_instance(prefab);
    zox_name("cluster");
    zox_set_parent_non_fragment(world, e, brain);
    zox_add(e, FindListeners);
    zox_set_tag(e, NeuronHeld, zox_has(brain, NeuronHeld));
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
