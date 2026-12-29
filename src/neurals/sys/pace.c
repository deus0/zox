// the beat of each pace. Those that go by it read last frame's side, so all workers see one
//  - after a long frame it's back in its own turn, they don't all think together from then on
void pace_beat_system(iter* it) {
    zox_sys_on_begin();
    const byte now = neural_now();
    const byte last = neural_last();
    zox_sys_begin();
    zox_sys_in(Rate);
    zox_sys_in(ClockDelta);
    zox_sys_out(PaceBeat);
    for (int i = 0; i < it->count; i++) {
        const float wait = 1 / Rate_[i].value;
        zox_sys_o(PaceBeat, beat);
        beat->left -= ClockDelta_[i].value;
        const byte thinks = beat->left <= 0;
        beat->does[now] = thinks ? pace_thinks : beat->does[last] == pace_thinks ? pace_keeps : pace_waits;
        beat->frames[now] = ++beat->since;
        if (thinks) {
            beat->since = 0;
            beat->left += wait * (floorf(-beat->left / wait) + 1);
        }
    }
    zox_sys_on_end();
} zoxd_system(pace_beat_system);

// a frame after it thought: what it said, owed and called goes on the other side too. Then nothing till it thinks again
void neuron_keep_system(iter* it) {
    zox_sys_on_begin();
    const byte now = neural_now();
    zox_sys_begin();
    zox_sys_in_up(PaceBeat);
    zox_sys_out(NeuronSignal);
    zox_sys_out(ClusterSignals);
    zox_sys_out(NeuronOwed);
    zox_sys_out(ClusterCall);
    zox_sys_out(BrainRewarded);
    const int count = up_PaceBeat->does[!now] == pace_keeps ? it->count : 0;
    for (int i = 0; i < count; i++) {
        if (NeuronSignal_) {
            neural_keep(NeuronSignal_[i].value, 1, now);
        }
        if (ClusterSignals_) {
            neural_keep(ClusterSignals_[i].value, ClusterSignals_[i].length / 2, now);
        }
        if (NeuronOwed_) {
            neural_keep(NeuronOwed_[i].value, NeuronOwed_[i].length / 2, now);
        }
        if (ClusterCall_) {
            neural_keep(ClusterCall_[i].value, 1, now);
        }
        if (BrainRewarded_) {
            neural_keep(BrainRewarded_[i].value, 1, now);
        }
    }
    zox_sys_on_end();
} zoxd_system(neuron_keep_system);

// held for a frame with all it has by now, then on
void brain_settle_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(PaceSettles);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (--PaceSettles_[i].value > 0) {
            brain_go_by(world, e, neural_pace_at(world, pace_held), 0);
        } else {
            brain_go_by(world, e, neural_pace_at(world, pace_still), !zox_has(e, BrainHeld));
            zox_remove(e, PaceSettles);
        }
    }
    zox_sys_on_end();
} zoxd_system(brain_settle_system);

// a brain that's let go for some frames, each counted as it runs
void brain_step_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(BrainSteps);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (--BrainSteps_[i].value <= 0) {
            zox_remove(e, BrainSteps);
            brain_hold(world, e, 1);
        }
    }
    zox_sys_on_end();
} zoxd_system(brain_step_system);
