// how often a brain thinks, or a cluster of its own. Between two thoughts nothing of it runs, it goes on saying what it last said
//  - all that think in the same frames share a pace, an entity: those that wait are passed over a table at a time, not a neuron at a time
zoxc_int(ThinkRate);            // times a second, 1 to 60, on a brain for all it has or on a cluster (neural_set_rate). 0 every frame
zoxc_int(PaceSettles);          // on a brain, frames till it goes by another pace, by then both sides of its signals are the same
zox_tag(BrainHeld);             // on a brain that doesn't think, i.e. to look into it. It goes on just as it would have
zoxc_int(BrainSteps);           // frames one that's held goes on for

typedef enum { pace_waits, pace_keeps, pace_thinks } pace_does;
typedef struct {
    byte does[2];               // by the frame, as a signal. After a thought it keeps for a frame: what was said goes on the other side too
    int frames[2];              // since the last thought, what this one makes up for
    int since;
    float left;                 // seconds till the next
} PaceBeat;                     // on a pace, how often by its Rate, without one it does the same each frame
zoxc_custom(PaceBeat);
zox_tag(NeuronPace);            // from a brain and all it has to its pace, none is every frame

static void zox_components_pace(ecs* world) {
    zoxd_int(ThinkRate);
    zoxd_int(PaceSettles);
    zoxd_tag(BrainHeld);
    zoxd_int(BrainSteps);
    zoxd(PaceBeat);
    zoxd_tag(NeuronPace);
    zox_add_id(zox_id(NeuronPace), EcsExclusive);
    zox_add_id(zox_id(NeuronPace), EcsTraversable);     // in a neuron's table unlike other links, that's what lets a table be passed over
}
