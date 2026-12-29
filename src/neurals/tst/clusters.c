// clusters, each many neurons in one entity: they say what as many small ones would

// a random cluster and the same as small neurons, both hearing [sources], themselves, loops and all. NULL [small]: only the cluster
static entity neural_random_cluster(ecs* world, entity brain, uint* seed, const entity* sources, int source_count, int neurons,
    entity* small)
{
    enum { most = 64, fan = 5 };
    int ends[most];
    uint hears[most * fan];
    float weights[most * fan];
    neuron_settings settings[most];
    cluster_source outside[most];
    int links = 0;
    for (int i = 0; i < source_count; i++) {
        outside[i] = (cluster_source) { sources[i], 0 };
    }
    for (int i = 0; i < neurons; i++) {
        settings[i] = (neuron_settings) { neural_random(seed, 0.5f), fabsf(neural_random(seed, 0.9f)),
            fabsf(neural_random(seed, 0.1f)), seed_next_range(seed, 0, 3) };
        if (small) {
            small[i] = spawn_neuron(world, prefab_neuron, brain);
            zox_setv(small[i], NeuronBias, settings[i].bias);
            zox_setv(small[i], NeuronHold, settings[i].hold);
            zox_setv(small[i], NeuronThreshold, settings[i].threshold);
            zox_setv(small[i], NeuronKind, settings[i].kind);
        }
        for (int j = 0; j < fan; j++) {
            hears[links] = seed_next_range(seed, 0, neurons + source_count);
            byte again = 0;
            for (int k = i ? ends[i - 1] : 0; k < links; k++) {
                again |= hears[k] == hears[links];
            }
            weights[links] = neural_random(seed, 0.5f);
            links += !again;
        }
        ends[i] = links;
    }
    for (int i = 0, link = 0; small && i < neurons; i++) {
        for (; link < ends[i]; link++) {
            const int from = hears[link];
            neuron_hear(world, small[i], from < neurons ? small[from] : sources[from - neurons], 0, weights[link]);
        }
    }
    const entity e = spawn_cluster(world, prefab_cluster, brain);
    cluster_wire(world, e, ends, neurons, hears, weights, outside, source_count);
    ClusterSettings all = { 0 };
    initialize_ClusterSettings(&all, neurons);
    memcpy(all.value, settings, neurons * sizeof(neuron_settings));
    zox_set_ptr(e, ClusterSettings, all);
    dispose_ClusterSettings(&all);
    return e;
}

// tst: cluster_batch, a cluster says exactly what as many small neurons do
//  - 40 random ones of 1 to 32 neurons of every kind, every other one steered every way, 30 frames each, and a small neuron that hears one in each
static void cluster_batch_check(ecs* world) {
    int wrong = 0;
    int silent = 0;
    for (int round = 0; round < 40; round++) {
        uint seed = seed_stream(4117, round + 1);
        const entity brain = spawn_brain(world, prefab_brain);
        entity senses[3];
        entity small[32];
        for (int i = 0; i < 3; i++) {
            senses[i] = neural_sensor(world, brain);
        }
        const int neurons = seed_next_range(&seed, 1, 33);
        const entity e = neural_random_cluster(world, brain, &seed, senses, 3, neurons, small);
        for (int i = 0; i < neuron_steer_attention && round % 2; i++) {
            const float weight = neural_random(&seed, 0.5f);
            neuron_steer_by(world, e, senses[i % 3], 0, i, weight);
            for (int j = 0; j < neurons; j++) {
                neuron_steer_by(world, small[j], senses[i % 3], 0, i, weight);
            }
        }
        const int one = seed_next_range(&seed, 0, neurons);
        const entity hears_small = neural_hearer(world, brain, small[one], 2);
        const entity hears_cluster = spawn_neuron(world, prefab_neuron, brain);
        neuron_hear(world, hears_cluster, e, one, 2);
        for (int frame = 0; frame < 30; frame++) {
            for (int i = 0; i < 3; i++) {
                zox_setm(senses[i], NeuronSense, neural_random(&seed, 1));
            }
            neural_frame(world);
            for (int i = 0; i < neurons; i++) {
                wrong += neuron_signal(world, e, i) != neuron_signal(world, small[i], 0);
                silent += neuron_signal(world, e, i) == 0;
            }
            wrong += neuron_signal(world, hears_cluster, 0) != neuron_signal(world, hears_small, 0);
        }
        zox_delete(brain);
    }
    zox_tst_check(!wrong, "[%i] signals differ from a small neuron's", wrong);
    zox_tst_check(silent < 10000, "[%i] signals of nothing, the brains hardly ran", silent);
}

// its own weights only once a reward moves them
static void cluster_kinds_learn(ecs* world, entity kind) {
    const entity brain = spawn_brain(world, prefab_brain);
    const entity sense = neural_sensor(world, brain);
    const entity taught = spawn_cluster(world, kind, brain);
    cluster_hear_outside(world, taught, &(cluster_source) { sense, 0 }, 1);
    neuron_hear(world, brain, taught, 1, 0.1f);
    zox_setv(brain, NeuronRate, 0.1f);
    zox_setm(sense, NeuronSense, 0.1f);
    for (int i = 0; i < 20; i++) {
        neural_frame(world);
    }
    const float* kinds = zox_get(kind, ClusterWeights)->value;
    zox_tst_check(zox_get(taught, ClusterWeights)->value == kinds, "not rewarded yet, it has its own weights");
    zox_setm(brain, BrainReward, 1);
    neural_frame(world);
    neural_frame(world);
    const float* learnt = zox_get(taught, ClusterWeights)->value;
    zox_tst_check(learnt != kinds && learnt[1] != 3, "rewarded, its weight is [%f]", learnt[1]);
    zox_tst_check(kinds[0] == 1 && kinds[1] == 3, "its kind learnt with it, [%f] and [%f]", kinds[0], kinds[1]);
    zox_delete(brain);
}

// tst: cluster_kinds, clusters made from a prefab share its wiring and weights, and outlive it and each other
//  - one whose weight is changed has its own from then on, and so has one whose brain learns once a reward moves it, the others keep theirs
static void cluster_kinds_check(ecs* world) {
    const entity brain = spawn_brain(world, prefab_brain);
    const entity sense = neural_sensor(world, brain);
    const entity kind = spawn_cluster(world, prefab_cluster, 0);
    zox_make_prefab(kind);
    const int ends[] = { 1, 2 };
    const uint hears[] = { 2, 0 };
    const float weights[] = { 1, 3 };
    const cluster_source outside = { sense, 0 };
    cluster_wire(world, kind, ends, 2, hears, weights, &outside, 1);
    const entity a = spawn_cluster(world, kind, brain);
    const entity b = spawn_cluster(world, kind, brain);
    zox_tst_check(zox_get(a, ClusterHears)->value == zox_get(b, ClusterHears)->value &&
        zox_get(a, ClusterEnds)->value == zox_get(kind, ClusterEnds)->value, "two of a kind don't share their wiring");
    zox_tst_check(zox_get(a, ClusterWeights)->value == zox_get(b, ClusterWeights)->value, "two of a kind don't share their weights");
    zox_tst_check(zox_get(a, ClusterSignals)->value != zox_get(b, ClusterSignals)->value, "two of a kind share signals");
    cluster_hear(world, a, 1, a, 0, 5);
    zox_tst_check(zox_get(a, ClusterWeights)->value != zox_get(b, ClusterWeights)->value, "changed, it still shares its weights");
    zox_tst_check(zox_get(b, ClusterWeights)->value == zox_get(kind, ClusterWeights)->value, "the other lost its kind's");
    cluster_kinds_learn(world, kind);
    zox_delete(kind);
    zox_setm(sense, NeuronSense, 1);
    for (int i = 0; i < 3; i++) {
        neural_frame(world);
    }
    zox_tst_check(neuron_signal(world, a, 1) == 5 && neuron_signal(world, b, 1) == 3, "without their prefab they say [%f] and [%f]",
        neuron_signal(world, a, 1), neuron_signal(world, b, 1));
    zox_delete(a);
    neural_frame(world);
    zox_tst_check(neuron_signal(world, b, 1) == 3, "without the other it says [%f]", neuron_signal(world, b, 1));
    zox_delete(brain);
}

// what a cluster owes the senses it hears, by the sense, both sides
static void cluster_owed_senses(ecs* world, entity e, const entity* senses, float owed[2][4]) {
    const ClusterOutside* outside = zox_get(e, ClusterOutside);
    const NeuronOwed* all = zox_get(e, NeuronOwed);
    const int neurons = zox_get(e, ClusterEnds)->length;
    for (int i = 0; i < 4; i++) {
        owed[0][i] = owed[1][i] = 0;
        for (int j = 0; j < outside->length; j++) {
            for (int side = 0; side < 2 && outside->value[j].source == senses[i]; side++) {
                owed[side][i] = all->value[side * (all->length / 2) + neurons + j];
            }
        }
    }
}

// tst: cluster_edits, a link put in, changed or cut in a cluster as it runs does what it does to small neurons
//  - 20 random ones, 40 edits each, one a frame: every signal and weight the same as the small ones'
//  - what's owed the senses it still hears isn't touched by an edit
//  - and every trace 40 frames later: a cluster adds up what's owed inside it, so a link cut there is still paid for a frame
static void cluster_edits_check(ecs* world) {
    double off = 0;
    double traces_off = 0;
    double largest = 0;
    int owed_off = 0;
    int owed_lost = 0;          // those it hears no more
    for (int round = 0; round < 20; round++) {
        uint seed = seed_stream(733, round + 1);
        const entity brain = spawn_brain(world, prefab_brain);
        zox_setm(brain, Rate, 0.0001f);
        entity senses[4];
        entity small[8];
        for (int i = 0; i < 4; i++) {
            senses[i] = neural_sensor(world, brain);
        }
        const entity e = neural_random_cluster(world, brain, &seed, senses, 2, 8, small);
        neuron_hear(world, brain, small[0], 0, 1);
        neuron_hear(world, brain, small[1], 0, 1);
        const entity other = spawn_brain(world, prefab_brain);
        zox_setm(other, Rate, 0.0001f);
        neuron_hear(world, other, e, 0, 1);
        neuron_hear(world, other, e, 1, 1);
        zox_set_parent_non_fragment(world, e, other);
        zox_setv(brain, NeuronRate, 0);
        zox_setv(other, NeuronRate, 0);
        zox_run(world, zox_id(neuron_listeners_system));
        for (int frame = 0; frame < 80; frame++) {
            const int to = seed_next_range(&seed, 0, 8);
            const int from = seed_next_range(&seed, 5, 12);        // mostly senses, so some are heard by none
            const float weight = neural_random(&seed, 0.5f);
            float owed[2][2][4];
            cluster_owed_senses(world, e, senses, owed[0]);
            if (frame >= 40) {
            } else if (seed_next_range(&seed, 0, 5) < 2) {
                neuron_hear(world, small[to], from < 8 ? small[from] : senses[from - 8], 0, weight);
                cluster_hear(world, e, to, from < 8 ? e : senses[from - 8], from < 8 ? from : 0, weight);
            } else {
                neuron_cut(world, small[to], from < 8 ? small[from] : senses[from - 8], 0);
                cluster_cut(world, e, to, from < 8 ? e : senses[from - 8], from < 8 ? from : 0);
            }
            cluster_owed_senses(world, e, senses, owed[1]);
            for (int i = 0; i < 8; i++) {
                const float before = owed[0][i / 4][i % 4];
                const float after = owed[1][i / 4][i % 4];
                owed_off += after != before && after != 0;
                owed_lost += after == 0 && before != 0;
            }
            for (int i = 0; i < 4; i++) {
                zox_setm(senses[i], NeuronSense, neural_random(&seed, 1));
            }
            neural_frame(world);
            for (int i = 0; i < 8; i++) {
                off = fmax(off, fabsf(neuron_signal(world, small[i], 0) - neuron_signal(world, e, i)));
            }
        }
        int link = 0;
        for (int i = 0; i < 8; i++) {
            const NeuronLinks* links = zox_get(small[i], NeuronLinks);
            for (int j = 0; j < links->length; j++, link++) {
                off = fmax(off, fabsf(links->value[j].weight - zox_get(e, ClusterWeights)->value[link]));
                const float trace = zox_get(small[i], NeuronTraces)->value[j];
                traces_off = fmax(traces_off, fabsf(trace - zox_get(e, NeuronTraces)->value[link]));
                largest = fmax(largest, fabsf(trace));
            }
        }
        zox_tst_check(link == zox_get(e, ClusterWeights)->length, "[%i] links in small neurons, [%i] in the cluster", link,
            zox_get(e, ClusterWeights)->length);
        zox_delete(brain);
        zox_delete(other);
    }
    zox_tst_check(!owed_off && owed_lost > 0, "[%i] of what's owed changed, [%i] gone", owed_off, owed_lost);
    zox_tst_check(off == 0, "the cluster's signals or weights are off by [%f]", off);
    zox_tst_check(largest > 0.1 && traces_off < largest * 0.0001, "its traces are off by [%f] of [%f]", traces_off, largest);
}
