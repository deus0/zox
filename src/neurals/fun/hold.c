// this frame's side as last frame's, for what doesn't run
static inline void neural_keep(float* value, int side, byte now) {
    memcpy(value + now * side, value + !now * side, side * sizeof(float));
}

// held from the next frame, or let go
void brain_hold(ecs* world, entity brain, byte held) {
    const ordered_children all = zox_get_ordered_children(world, brain);
    zox_set_tag(brain, NeuronHeld, held);
    for (int i = 0; i < all.length; i++) {
        zox_set_tag(all.value[i], NeuronHeld, held);
    }
}

// lets it go on for some frames, then it's held
void brain_step(ecs* world, entity brain, int frames) {
    zox_setv(brain, BrainSteps, frames);
    brain_hold(world, brain, 0);
}
