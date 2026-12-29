entity prefab_cluster;

entity spawn_prefab_cluster(ecs* world) {
    zox_prefab();
    zox_prefab_name("cluster");
    zox_add(e, Cluster);
    zox_add(e, ClusterEnds);
    zox_add(e, ClusterHears);
    zox_add(e, ClusterWeights);
    zox_add(e, ClusterSignals);
    zox_add(e, ClusterOutside);
    zox_add(e, NeuronTraces);
    zox_add(e, NeuronOwed);
    zox_add(e, NeuronListeners);
    return e;
}
