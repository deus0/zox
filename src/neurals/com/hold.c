// a brain held still, i.e. to look into one, that goes on just as it would have
zox_tag(NeuronHeld);            // on a brain and all it has: nothing of it runs and both sides stay as they were last
zoxc_int(BrainSteps);           // frames it goes on for till it's held again

static void zox_components_hold(ecs* world) {
    zoxd_tag(NeuronHeld);
    zoxd_int(BrainSteps);
}
