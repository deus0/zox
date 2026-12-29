// a neuron turning another up or down in place of feeding it. What steers a neuron is a list of its own, beside its links
//  - a cluster is steered as a whole. One neuron to be steered alone is a small one
typedef enum {
    neuron_steer_sense,         // times what it hears, 1 as it is, 0 to 4
    neuron_steer_excite,        // added to what it hears
    neuron_steer_threshold,     // added to its own, as those after
    neuron_steer_hold,
    neuron_steer_rate,
    neuron_steer_activity,      // times what it says, 1 as it is, 0 to 1. A cluster's attention goes by it too
    neuron_steer_attention,     // a cluster's
    neuron_steer_count,
} neuron_steer;

typedef struct {
    entity source;
    int index;                  // which of a cluster's
    float weight;
    neuron_steer what;
} neuron_steering;
zoxc_arrayd(NeuronSteers, neuron_steering)

typedef struct {
    float value[neuron_steer_count];
} NeuronSteered;                // how far it's turned this frame, 0 not at all
zoxc_custom(NeuronSteered);

static void zox_components_steering(ecs* world) {
    zoxd_arrayd(NeuronSteers);
    zoxd(NeuronSteered);
}
