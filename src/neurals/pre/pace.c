#define pace_frames 60          // a second: as many turns as frames pass between two thoughts, so each frame has as many brains

// the paces are the children of NeuronPace itself: these two, then one for each rate and turn, slowest first
enum {
    pace_held,                  // keeps
    pace_still,                 // waits, once what's held is on both sides
    paces_held,
};

static inline int pace_turns(int rate) {
    return (pace_frames + rate - 1) / rate;
}

static entity spawn_pace(ecs* world, pace_does does, float left) {
    const entity e = zox_new();
    zox_name("pace");
    zox_set(e, PaceBeat, { .does = { does, does }, .left = left });
    zox_set_parent_non_fragment(world, e, zox_id(NeuronPace));
    return e;
}

static void spawn_neural_paces(ecs* world) {
    zox_add_ordered_children(zox_id(NeuronPace));
    spawn_pace(world, pace_keeps, 0);
    spawn_pace(world, pace_waits, 0);
    for (int rate = 1; rate <= pace_frames; rate++) {
        for (int i = 0; i < pace_turns(rate); i++) {
            const entity e = spawn_pace(world, pace_waits, (i + 1.0f) / (rate * pace_turns(rate)));
            zox_setv(e, Rate, rate);
            zox_setv(e, ClockTime, 0);
            zox_setv(e, ClockDelta, 0);
        }
    }
}
