typedef enum {
    neural_activation_linear,
    neural_activation_relu,
    neural_activation_tanh,
} neural_activation_kind;
#define neural_activation_limit 1024.0f     // the loudest signal

// a small neuron: an entity under its brain, what it hears and how much of it are its own
//  - its signal has two sides, by the frame: this frame's is written, last frame's read, so all neurons can run at once on any worker
typedef struct {
    float value[2];
} NeuronSignal;
zoxc_custom(NeuronSignal);

// one neuron heard: a small one, or one of a cluster's
typedef struct {
    entity source;
    int index;      // which of a cluster's
    float weight;
} neuron_link;
zoxc_arrayd(NeuronLinks, neuron_link)

// what's added to a neuron that's to do more than add up what it hears
zoxc_float(NeuronSense);        // from outside, the game writes it
zoxc_float(NeuronBias);
zoxc_byte(NeuronKind);          // neural_activation_kind
zoxc_float(NeuronHold);         // of its own last signal it keeps, 0 to 1
zoxc_float(NeuronThreshold);    // quieter than this it says nothing

static void zox_components_neurons(ecs* world) {
    zoxd(NeuronSignal);
    zoxd_arrayd(NeuronLinks);
    zoxd_float(NeuronSense);
    zoxd_float(NeuronBias);
    zoxd_byte(NeuronKind);
    zoxd_float(NeuronHold);
    zoxd_float(NeuronThreshold);
}
