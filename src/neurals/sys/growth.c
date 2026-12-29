#define brain_progress_least 0.025f     // of the reward it's used to, less than this better is none
#define brain_progress_good 0.95f       // it needs no more neurons
#define neuron_grown_weight 2.0f
#define neuron_idle_weight 0.05f        // a link this weak that had no part in what was lately done does nothing
#define neuron_idle_trace 0.01f

// is it still getting better, by the reward it's used to. Not rewarded since the last look it's left alone
//  - rewards are up to 1
void brain_progress_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in_turn(frames);
    zox_sys_in(GrowthWait);
    zox_sys_in(ClockDelta);
    zox_sys_in(BrainUsual);
    zox_sys_out(BrainProgress);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(BrainProgress, progress);
        progress->left -= ClockDelta_[i].value * frames;
        if (progress->left > 0) {
            continue;
        }
        const float usual = BrainUsual_[i].value;
        if (usual < brain_progress_good && usual < progress->before + brain_progress_least && usual != progress->before) {
            zox_add(e, BrainGrows);
        } else if (usual != progress->before) {
            zox_add(e, BrainPrunes);
        }
        *progress = (BrainProgress) { GrowthWait_[i].value, usual };
    }
    zox_sys_on_end();
} zoxd_system(brain_progress_system);

static inline int neuron_count(ecs* world, entity e) {
    const ClusterEnds* ends = zox_get(e, ClusterEnds);
    return ends ? ends->length : 1;
}

static byte brain_hears(ecs* world, entity brain, entity e) {
    const NeuronLinks* outputs = zox_get(brain, NeuronLinks);
    for (int i = 0; i < outputs->length; i++) {
        if (outputs->value[i].source == e) {
            return 1;
        }
    }
    return 0;
}

// one of its neurons at random but the outputs, a loud one if [active], source 0 if there's none
static cluster_source brain_pick_neuron(ecs* world, entity brain, uint* seed, byte active) {
    const ordered_children all = zox_get_ordered_children(world, brain);
    cluster_source picked = { 0 };
    uint found = 0;
    for (int i = 0; i < all.length; i++) {
        const entity e = all.value[i];
        const int count = brain_hears(world, brain, e) ? 0 : neuron_count(world, e);
        for (int j = 0; j < count; j++) {
            if ((!active || fabsf(neuron_signal(world, e, j)) > 0.01f) && seed_next(seed) % ++found == 0) {
                picked = (cluster_source) { e, j };
            }
        }
    }
    return picked;
}

// does it turn any other up or down: what it's for isn't in its traces then
static byte brain_steers(ecs* world, ordered_children all, entity e) {
    for (int i = 0; i < all.length; i++) {
        const NeuronSteers* steers = zox_get(all.value[i], NeuronSteers);
        for (int j = 0; steers && j < steers->length; j++) {
            if (steers->value[j].source == e) {
                return 1;
            }
        }
    }
    return 0;
}

static inline float brain_random(uint* seed, float most) {
    return (seed_next(seed) / 4294967296.0f * 2 - 1) * most;
}

// a neuron that hears one that's loud now and another, and is heard by the outputs at no weight yet: what it does isn't changed by it,
//  only what it can learn
void brain_grow_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(BrainRoom);
    zox_sys_in(NeuronLinks);
    zox_sys_out(Seed);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_remove(e, BrainGrows);
        const ordered_children all = zox_get_ordered_children(world, e);
        int neurons = 0;
        for (int j = 0; j < all.length; j++) {
            neurons += neuron_count(world, all.value[j]);
        }
        uint seed = Seed_[i].value;
        const cluster_source first = neurons < BrainRoom_[i].value ? brain_pick_neuron(world, e, &seed, 1) : (cluster_source) { 0 };
        const cluster_source second = first.source ? brain_pick_neuron(world, e, &seed, 0) : first;
        if (first.source) {
            NeuronLinks links = { 0 };
            add_to_NeuronLinks(&links, (neuron_link) { first.source, first.index, brain_random(&seed, neuron_grown_weight) });
            if (second.source != first.source || second.index != first.index) {
                add_to_NeuronLinks(&links, (neuron_link) { second.source, second.index, brain_random(&seed, neuron_grown_weight) });
            }
            const entity grown = spawn_grown_neuron(world, e, brain_random(&seed, neuron_grown_weight / 2), links);
            dispose_NeuronLinks(&links);
            neuron_find_listeners(world, first.source);
            neuron_find_listeners(world, second.source);
            const NeuronLinks* outputs = &NeuronLinks_[i];
            for (int j = 0; j < outputs->length; j++) {
                const neuron_link output = outputs->value[j];
                byte again = !zox_alive(output.source);     // one change a cluster a frame, so only one of its outputs hears it
                for (int k = 0; k < j; k++) {
                    again |= outputs->value[k].source == output.source;
                }
                if (!again && zox_has(output.source, Cluster)) {
                    cluster_hear(world, output.source, output.index, grown, 0, 0);
                } else if (!again) {
                    neuron_hear(world, output.source, grown, 0, 0);
                }
            }
        }
        Seed_[i].value = seed;
    }
    zox_sys_on_end();
} zoxd_system(brain_grow_system);

// it's doing better: each of its neurons may let go of a link that does nothing
void brain_prune_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const ordered_children all = zox_get_ordered_children(world, e);
        zox_remove(e, BrainPrunes);
        for (int j = 0; j < all.length; j++) {
            if (!brain_steers(world, all, all.value[j])) {
                zox_add(all.value[j], NeuronPrunes);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(brain_prune_system);

static inline byte neuron_link_idle(float weight, float trace, float weakest) {
    return fabsf(weight) <= neuron_idle_weight && fabsf(weight) < fabsf(weakest) && fabsf(trace) <= neuron_idle_trace;
}

// a neuron lets go of its weakest link that does nothing, never its last. A grown one none hears any more is gone itself
void neuron_prune_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NeuronTraces);
    zox_sys_in(NeuronListeners);
    zox_sys_in(NeuronLinks);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(NeuronTraces, traces);
        zox_sys_i(NeuronListeners, listeners);
        zox_sys_i(NeuronLinks, links);
        zox_remove(e, NeuronPrunes);
        if (!listeners->length && zox_has(e, NeuronGrown)) {
            for (int j = 0; j < links->length; j++) {
                neuron_find_listeners(world, links->value[j].source);
            }
            zox_delete(e);
            continue;
        }
        neuron_link idle = { .weight = 1 };
        for (int j = 0; links->length > 1 && j < int_min(links->length, traces->length); j++) {
            if (neuron_link_idle(links->value[j].weight, traces->value[j], idle.weight)) {
                idle = links->value[j];
            }
        }
        if (idle.source) {
            neuron_cut(world, e, idle.source, idle.index);
        }
    }
    zox_sys_on_end();
} zoxd_system(neuron_prune_system);

// a cluster lets go of the weakest of all its neurons'
void cluster_prune_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NeuronTraces);
    zox_sys_in(ClusterEnds);
    zox_sys_in(ClusterHears);
    zox_sys_in(ClusterWeights);
    zox_sys_in(ClusterOutside);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(NeuronTraces, traces);
        zox_sys_i(ClusterEnds, ends);
        zox_sys_i(ClusterHears, hears);
        zox_sys_i(ClusterWeights, weights);
        zox_sys_i(ClusterOutside, outside);
        zox_remove(e, NeuronPrunes);
        int neuron = 0;
        int idle = -1;
        for (int j = 0, link = 0; j < ends->length && traces->length == weights->length; j++) {
            for (const int first = link; link < ends->value[j]; link++) {
                if (ends->value[j] - first > 1 && neuron_link_idle(weights->value[link], traces->value[link], idle < 0 ? 1 : weights->value[idle])) {
                    idle = link;
                    neuron = j;
                }
            }
        }
        if (idle >= 0) {
            const int from = (int) hears->value[idle] - ends->length;
            cluster_cut(world, e, neuron, from < 0 ? e : outside->value[from].source, from < 0 ? from + ends->length : outside->value[from].index);
        }
    }
    zox_sys_on_end();
} zoxd_system(cluster_prune_system);
