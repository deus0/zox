entity spawn_brain(ecs* world, entity prefab) {
    zox_instance(prefab);
    zox_name("brain");
    return e;
}

entity spawn_neuron(ecs* world, entity prefab, entity brain) {
    zox_instance(prefab);
    zox_name("neuron");
    zox_set_parent_non_fragment(world, e, brain);
    return e;
}

// its neurons come with its wiring (cluster_wire), a prefab with it set gives each its own weights
entity spawn_cluster(ecs* world, entity prefab, entity brain) {
    zox_instance(prefab);
    zox_name("cluster");
    zox_set_parent_non_fragment(world, e, brain);
    return e;
}
