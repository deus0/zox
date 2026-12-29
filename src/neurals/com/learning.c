// what a brain does and learns by
zoxc_float(NeuronRate);         // how much a reward moves a weight: a brain that has it learns, a neuron's or cluster's own goes before it
zoxc_float(TraceFade);          // how much of a trace is left a frame later, 0 to 1
zoxc_int(BrainAction);          // which of the outputs it hears was picked
zoxc_arrayd(BrainChances, float)    // each output's of being picked
zoxc_float(BrainCurious);       // how much of its luck goes to any output alike, 0 to 1: it never stops trying the others
zoxc_float(BrainReward);        // since last frame: the game adds to it
zoxc_float(BrainUsual);         // the reward it's used to: it learns by how much better or worse one is

typedef struct {
    float value[2];             // by the frame, as a signal
} BrainRewarded;
zoxc_custom(BrainRewarded);

typedef struct {
    float value;                // the draw that picks, 0 to 1, held a while so an action isn't dropped at once
    float left;                 // seconds till the next draw
} BrainLuck;
zoxc_custom(BrainLuck);

// what follows is only on the neurons of a brain that learns (sys/listeners.c gives it them)
// each link's part in what was lately done, fading
zoxc_arrayd(NeuronTraces, float)
// what's passed back to those heard, how much a little more of each would have helped: two sides by the frame
zoxc_arrayd(NeuronOwed, float)

// who hears a neuron or one of a cluster's, and where they owe it
typedef struct {
    entity listener;
    int link;
    int index;
} neuron_listener;
zoxc_arrayd(NeuronListeners, neuron_listener)
zox_tag(FindListeners);         // new, or someone hears it since, or doesn't, or its brain has begun to learn

static void zox_components_learning(ecs* world) {
    zoxd_float(NeuronRate);
    zoxd_float(TraceFade);
    zoxd_int(BrainAction);
    zoxd_arrayd(BrainChances);
    zoxd_float(BrainCurious);
    zoxd_float(BrainReward);
    zoxd_float(BrainUsual);
    zoxd(BrainRewarded);
    zoxd(BrainLuck);
    zoxd_arrayd(NeuronTraces);
    zoxd_arrayd(NeuronOwed);
    zoxd_arrayd(NeuronListeners);
    zoxd_tag(FindListeners);
}
