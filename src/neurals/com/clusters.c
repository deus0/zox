// a cluster: an entity that holds many neurons, gone through in one batch
//  - who hears what and the weights are shared by the clusters made alike, their signals are their own
//  - a neuron in it hears by number: one of the cluster's own under how many it has, past them one from outside
zoxc_neural_shared(ClusterEnds, int)        // where each neuron's links end, so also how many neurons
zoxc_neural_shared(ClusterHears, uint)      // each link's, what it hears
zoxc_neural_shared(ClusterWeights, float)   // each link's, its own once it learns
zoxc_arrayd(ClusterSignals, float)          // two sides by the frame as a small neuron's, each its neurons' then those from outside

typedef struct {
    entity source;
    int index;
} cluster_source;
zoxc_arrayd(ClusterOutside, cluster_source)

// one of its neurons', for a cluster with any that do more than add up
typedef struct {
    float bias, hold, threshold;
    neural_activation_kind kind;
} neuron_settings;
zoxc_neural_shared(ClusterSettings, neuron_settings)

static void zox_components_clusters(ecs* world) {
    zoxd_arrayd(ClusterEnds);
    zoxd_arrayd(ClusterHears);
    zoxd_arrayd(ClusterWeights);
    zoxd_arrayd(ClusterSignals);
    zoxd_arrayd(ClusterOutside);
    zoxd_arrayd(ClusterSettings);
}
