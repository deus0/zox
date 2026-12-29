// what one made from a prefab hears, each in the place of its kind's
void cluster_hear_outside(ecs* world, entity e, const cluster_source* outside, int count) {
    ClusterOutside all = { 0 };
    initialize_ClusterOutside(&all, count);
    memcpy(all.value, outside, count * sizeof(cluster_source));
    zox_set_ptr(e, ClusterOutside, all);
    dispose_ClusterOutside(&all);
    for (int i = 0; i < count; i++) {
        neuron_find_listeners(world, outside[i].source);
    }
}

// a cluster's neurons and links as a whole, [hears] as in com/clusters.c. Its weights are copied, its signals start silent
void cluster_wire(ecs* world, entity e, const int* ends, int neurons, const uint* hears, const float* weights,
    const cluster_source* outside, int outside_count)
{
    const int links = ends[neurons - 1];
    ClusterEnds new_ends = { 0 };
    ClusterHears new_hears = { 0 };
    ClusterWeights new_weights = { 0 };
    ClusterSignals signals = { 0 };
    ClusterOutside new_outside = { 0 };
    initialize_ClusterEnds(&new_ends, neurons);
    initialize_ClusterHears(&new_hears, links);
    initialize_ClusterWeights(&new_weights, links);
    initialize_ClusterSignals(&signals, 2 * (neurons + outside_count));
    initialize_ClusterOutside(&new_outside, outside_count);
    memcpy(new_ends.value, ends, neurons * sizeof(int));
    memset(signals.value, 0, signals.length * sizeof(float));
    if (links) {
        memcpy(new_hears.value, hears, links * sizeof(uint));
        memcpy(new_weights.value, weights, links * sizeof(float));
    }
    if (outside_count) {
        memcpy(new_outside.value, outside, outside_count * sizeof(cluster_source));
    }
    zox_set_ptr(e, ClusterEnds, new_ends);
    zox_set_ptr(e, ClusterHears, new_hears);
    zox_set_ptr(e, ClusterWeights, new_weights);
    zox_set_ptr(e, ClusterSignals, signals);
    zox_set_ptr(e, ClusterOutside, new_outside);
    dispose_ClusterEnds(&new_ends);
    dispose_ClusterHears(&new_hears);
    dispose_ClusterWeights(&new_weights);
    dispose_ClusterSignals(&signals);
    dispose_ClusterOutside(&new_outside);
    if (zox_has(e, NeuronOwed)) {
        neuron_keep_credit(world, e, NULL, links, NULL, NULL, neurons + outside_count, NULL);
    }
    zox_add(e, FindListeners);
    for (int i = 0; i < outside_count; i++) {
        neuron_find_listeners(world, outside[i].source);
    }
}
