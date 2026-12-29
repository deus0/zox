// tst: brain_paces, one that thinks 15 times a second says in as many thoughts what one that thinks every frame does
//  - three neurons that hear each other round, and a cluster: the same to the digit, whichever frames it thinks in
//  - between two thoughts it says the same every frame, and a hundred like it don't think in the same frames, also after a long one
//  - what holds and what's remembered comes to as much in a second, and a reward counts once
//  - a cluster slower than its brain
enum { paces_rate = 15, paces_apart = 4, paces_thoughts = 24 };

static entity neural_paced_brain(ecs* world, int rate, entity* loop, entity* cluster) {
    static const int ends[] = { 2, 4, 5 };
    static const uint hears[] = { 3, 1, 3, 2, 0 };
    static const float weights[] = { 0.7f, -0.9f, 0.4f, 0.8f, 0.6f };
    const entity brain = spawn_brain(world, prefab_brain);
    for (int i = 0; i < 3; i++) {
        loop[i] = spawn_neuron(world, prefab_neuron, brain);
        zox_setv(loop[i], NeuronBias, 0.2f * (i + 1));
        zox_setv(loop[i], NeuronKind, neural_activation_tanh);
    }
    for (int i = 0; i < 3; i++) {
        neuron_hear(world, loop[i], loop[(i + 1) % 3], 0, i ? 0.9f : -1.3f);
    }
    *cluster = spawn_cluster(world, prefab_cluster, brain);
    cluster_wire(world, *cluster, ends, 3, hears, weights, &(cluster_source) { loop[0], 0 }, 1);
    neuron_hear(world, brain, *cluster, 2, 1);
    if (rate) {
        neural_set_rate(world, brain, rate);
    }
    return brain;
}

static void neural_paced_said(ecs* world, const entity* loop, entity cluster, float* said) {
    for (int i = 0; i < 6; i++) {
        said[i] = i < 3 ? neuron_signal(world, loop[i], 0) : neuron_signal(world, cluster, i - 3);
    }
}

static void neural_pace_thoughts(ecs* world) {
    float said[paces_thoughts][6];
    entity loop[3], cluster;
    entity brain = neural_paced_brain(world, 0, loop, &cluster);
    for (int i = 0; i < paces_thoughts; i++) {
        neural_frame(world);
        neural_paced_said(world, loop, cluster, said[i]);
    }
    zox_delete(brain);
    brain = neural_paced_brain(world, paces_rate, loop, &cluster);
    float before[6] = { 0 };
    int thoughts = 0, since = 0, wrong = 0, apart = 0;
    for (int frame = 0; frame < 300 && thoughts < paces_thoughts; frame++) {
        neural_frame(world);
        float now[6];
        neural_paced_said(world, loop, cluster, now);
        since++;
        if (memcmp(now, before, sizeof(now))) {
            wrong += memcmp(now, said[thoughts], sizeof(now)) != 0;
            apart += thoughts && since != paces_apart;
            thoughts++;
            since = 0;
        }
        memcpy(before, now, sizeof(now));
    }
    zox_tst_check(thoughts == paces_thoughts && !wrong, "of [%i] thoughts [%i] aren't what one that thinks every frame says", thoughts, wrong);
    zox_tst_check(!apart, "[%i] thoughts aren't [%i] frames apart", apart, paces_apart);
    zox_delete(brain);
}

static void neural_pace_turns(ecs* world) {
    enum { many = 100 };
    entity brains[many], senses[many];
    float before[many] = { 0 };
    int thought[60] = { 0 };
    for (int i = 0; i < many; i++) {
        brains[i] = spawn_brain(world, prefab_brain);
        senses[i] = neural_sensor(world, brains[i]);
        neural_set_rate(world, brains[i], paces_rate);
    }
    // a frame of half a second
    const ordered_children paces = zox_get_ordered_children(world, zox_id(NeuronPace));
    for (int i = 0; i < paces.length; i++) {
        zox_getm(paces.value[i], PaceBeat)->left -= 0.5f;
    }
    for (int frame = 0; frame < 70; frame++) {
        for (int i = 0; i < many; i++) {
            zox_setm(senses[i], NeuronSense, (frame + 1) * 0.01f);
        }
        neural_frame(world);
        for (int i = 0; i < many; i++) {
            const float now = neuron_signal(world, senses[i], 0);
            if (frame >= 10) {
                thought[frame - 10] += now != before[i];
            }
            before[i] = now;
        }
    }
    int all = 0, most = 0;
    for (int i = 0; i < 60; i++) {
        all += thought[i];
        most = int_max(most, thought[i]);
    }
    zox_tst_check(all == many * paces_rate, "in a second [%i] think [%i] times", many, all);
    zox_tst_check(most < many / paces_apart * 2, "[%i] of [%i] think in one frame", most, many);
    for (int i = 0; i < many; i++) {
        zox_delete(brains[i]);
    }
}

// a neuron that holds and one that learns to be loud, a cluster's between them: after a second and after a reward
typedef struct {
    float held, trace, usual, learnt, clustered;
} neural_pace_sum;

static neural_pace_sum neural_pace_second(ecs* world, int rate, int clusters) {
    const entity brain = spawn_brain(world, prefab_brain);
    const entity sense = neural_sensor(world, brain);
    const entity holds = neural_sensor(world, brain);
    const entity output = spawn_neuron(world, prefab_neuron, brain);
    const entity cluster = spawn_cluster(world, prefab_cluster, brain);
    cluster_wire(world, cluster, (const int[]) { 1 }, 1, (const uint[]) { 1 }, (const float[]) { 0.5f }, &(cluster_source) { sense, 0 }, 1);
    zox_setm(sense, NeuronSense, 0.5f);
    zox_setm(holds, NeuronSense, 0.01f);
    zox_setv(holds, NeuronHold, 0.98f);
    neuron_hear(world, output, sense, 0, 0.5f);
    neuron_hear(world, output, cluster, 0, 0.5f);
    neuron_hear(world, brain, output, 0, 1);
    zox_setv(brain, NeuronRate, 0.1f);
    zox_setm(brain, Rate, 0.0001f);
    zox_setm(brain, TraceFade, 0.95f);
    if (rate) {
        neural_set_rate(world, brain, rate);
    }
    if (clusters) {
        neural_set_rate(world, cluster, clusters);
    }
    for (int i = 0; i < 150; i++) {
        neural_frame(world);
    }
    neural_pace_sum sum = { .held = neuron_signal(world, holds, 0), .trace = zox_get(output, NeuronTraces)->value[0] };
    const float weight = zox_get(output, NeuronLinks)->value[0].weight;
    const float weight_clustered = zox_get(cluster, ClusterWeights)->value[0];
    zox_setm(brain, BrainReward, 0.5f);
    for (int i = 0; i < 40; i++) {
        neural_frame(world);
    }
    sum.usual = zox_getv(brain, BrainUsual);
    sum.learnt = zox_get(output, NeuronLinks)->value[0].weight - weight;
    sum.clustered = zox_get(cluster, ClusterWeights)->value[0] - weight_clustered;
    zox_delete(brain);
    return sum;
}

static inline byte neural_pace_near(float a, float b) {
    return b != 0 && fabsf(a - b) < fabsf(b) * 0.05f;
}

static void brain_paces_check(ecs* world) {
    neural_pace_thoughts(world);
    neural_pace_turns(world);
    const neural_pace_sum each = neural_pace_second(world, 0, 0);
    const int rates[][2] = { { paces_rate, 0 }, { 0, paces_rate }, { 30, 10 } };
    for (int i = 0; i < 3; i++) {
        const neural_pace_sum slow = neural_pace_second(world, rates[i][0], rates[i][1]);
        zox_tst_check(neural_pace_near(slow.held, each.held), "at [%i] a second it holds [%f] not [%f]", rates[i][0], slow.held, each.held);
        zox_tst_check(neural_pace_near(slow.trace, each.trace), "at [%i] a second it remembers [%f] not [%f]", rates[i][0], slow.trace, each.trace);
        zox_tst_check(slow.usual == each.usual, "at [%i] a second it's used to [%f] not [%f]", rates[i][0], slow.usual, each.usual);
        zox_tst_check(neural_pace_near(slow.learnt, each.learnt), "at [%i] a second it learnt [%f] not [%f]", rates[i][0], slow.learnt, each.learnt);
        zox_tst_check(neural_pace_near(slow.clustered, each.clustered), "at [%i] a second and its cluster at [%i] that learnt [%f] not [%f]",
            rates[i][0], rates[i][1], slow.clustered, each.clustered);
    }
}
