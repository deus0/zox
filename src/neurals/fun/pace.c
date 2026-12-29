// this frame's side as last frame's, for what doesn't run
static inline void neural_keep(float* value, int side, byte now) {
    memcpy(value + now * side, value + !now * side, side * sizeof(float));
}

// frames a thought now makes up for, 0 it's not its turn
static inline int neural_turn(const PaceBeat* pace) {
    const byte last = neural_last();
    return !pace ? 1 : pace->does[last] == pace_thinks ? pace->frames[last] : 0;
}

// the same, for what goes by its brain's and not its own
static inline int neural_brain_turn(ecs* world, entity brain) {
    const entity pace = zox_get_link(world, brain, NeuronPace);
    return neural_turn(pace ? zox_get(pace, PaceBeat) : NULL);
}

// the first field of a system that goes by a brain's pace, [in] ?neurals.PaceBeat(up neurals.NeuronPace): a table that waits is left at once
#define zox_sys_in_turn(frames) \
    zox_sys_in_up(PaceBeat); \
    const int frames = neural_turn(up_PaceBeat); \
    if (!frames) { \
        zox_sys_on_end(); \
        return; \
    }

// what's left of something after so many frames, by what's left after one
static inline float neural_left(float keeps, int frames) {
    return frames == 1 ? keeps : powf(keeps, frames);
}

// and how much there is of what was added in each of them
static inline float neural_added(float keeps, int frames) {
    return frames == 1 ? 1 : keeps >= 1 ? frames : (1 - powf(keeps, frames)) / (1 - keeps);
}

static inline entity neural_pace_at(ecs* world, int at) {
    return zox_get_ordered_children(world, zox_id(NeuronPace)).value[at];
}

// the pace of a rate that [e] has its turn in, 0 for every frame
static entity neural_pace(ecs* world, int rate, entity e) {
    int at = paces_held + (rate ? ((uint) e * 2654435761u >> 8) % pace_turns(rate) : 0);    // ids of brains alike are as far apart, that would be one turn
    for (int i = 1; i < rate; i++) {
        at += pace_turns(i);
    }
    return rate ? neural_pace_at(world, at) : 0;
}

static inline int neural_rate(ecs* world, entity e) {
    const ThinkRate* rate = zox_get(e, ThinkRate);
    return rate ? rate->value : 0;
}

// a brain and all it has by one pace, or by [their_own]: a cluster's if it's slower than its brain
static void brain_go_by(ecs* world, entity brain, entity pace, byte their_own) {
    const ordered_children all = zox_get_ordered_children(world, brain);
    const int rate = neural_rate(world, brain);
    pace = their_own ? neural_pace(world, rate, brain) : pace;
    zox_set_link(world, brain, NeuronPace, pace);
    for (int i = 0; i < all.length; i++) {
        const int own = their_own ? neural_rate(world, all.value[i]) : 0;
        zox_set_link(world, all.value[i], NeuronPace, own && (!rate || own < rate) ? neural_pace(world, own, all.value[i]) : pace);
    }
}

// held from the next frame, then on at its rate, or still if it's held on
static void brain_settle(ecs* world, entity brain) {
    brain_go_by(world, brain, neural_pace_at(world, pace_held), 0);
    zox_setv(brain, PaceSettles, 3);
}

// a brain with all it has, or a cluster alone, thinks so many times a second, 0 every frame. A cluster never more often than its brain
//  - what fades or adds up makes up for the frames between. A signal goes one neuron further a thought, so it's as much slower to answer
void neural_set_rate(ecs* world, entity e, int rate) {
    zox_setv(e, ThinkRate, int_clamp(rate, 0, pace_frames));
    brain_settle(world, zox_has(e, Brain) ? e : zox_get_parent(world, e));
}

// held from the next frame, or let go
void brain_hold(ecs* world, entity brain, byte held) {
    zox_set_tag(brain, BrainHeld, held);
    if (held) {
        brain_settle(world, brain);
    } else if (!zox_has(brain, PaceSettles)) {
        brain_go_by(world, brain, 0, 1);
    }
}

// lets it go on for some frames, then it's held
void brain_step(ecs* world, entity brain, int frames) {
    zox_setv(brain, BrainSteps, frames);
    brain_hold(world, brain, 0);
}
