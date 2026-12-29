// neurons that turn others up or down, and clusters that rest while there's more than the brain can attend to

// tst: neuron_steered, what each way of steering does to a neuron and to a cluster of one, by hand
//  - it hears 2 at a weight of 0.5, adds 0.25, keeps none. The one that steers says 0.5
//  - it says the same as ever once that one's gone
static void neuron_steered_check(ecs* world) {
    typedef struct {
        neuron_steer what;
        float weight, says, again;      // the first frame it's steered, and the one after
    } steered_case;
    static const steered_case cases[] = {
        { neuron_steer_sense, 1, 1.75f, 1.75f }, { neuron_steer_sense, -9, 0.25f, 0.25f }, { neuron_steer_excite, 1, 1.75f, 1.75f },
        { neuron_steer_threshold, 2, 1.25f, 1.25f }, { neuron_steer_threshold, 3, 0, 0 }, { neuron_steer_hold, 1, 1.875f, 2.1875f },
        { neuron_steer_activity, -1, 0.625f, 0.625f }, { neuron_steer_activity, -4, 0, 0 }, { neuron_steer_activity, 4, 1.25f, 1.25f },
        { neuron_steer_rate, 1, 1.25f, 1.25f },
    };
    for (int i = 0; i < (int) (sizeof(cases) / sizeof(*cases)); i++) {
        const steered_case by = cases[i];
        const entity brain = spawn_brain(world, prefab_brain);
        const entity sense = neural_sensor(world, brain);
        const entity steers = neural_sensor(world, brain);
        const entity small = neural_hearer(world, brain, sense, 0.5f);
        const entity cluster = spawn_cluster(world, prefab_cluster, brain);
        zox_setm(sense, NeuronSense, 2);
        zox_setm(steers, NeuronSense, 0.5f);
        zox_setv(small, NeuronBias, 0.25f);
        const int ends = 1;
        const uint hears = 1;
        const float weight = 0.5f;
        const cluster_source outside = { sense, 0 };
        cluster_wire(world, cluster, &ends, 1, &hears, &weight, &outside, 1);
        cluster_set_neuron(world, cluster, 0, (neuron_settings) { .bias = 0.25f });
        for (int frame = 0; frame < 3; frame++) {
            neural_frame(world);
        }
        zox_tst_check(neuron_signal(world, small, 0) == 1.25f, "not steered it says [%f]", neuron_signal(world, small, 0));
        neuron_steer_by(world, small, steers, 0, by.what, by.weight);
        neuron_steer_by(world, cluster, steers, 0, by.what, by.weight);
        for (int frame = 0; frame < 2; frame++) {
            neural_frame(world);
            const float says = neuron_signal(world, small, 0);
            const float cluster_says = neuron_signal(world, cluster, 0);
            const float expected = frame ? by.again : by.says;
            zox_tst_check(says == expected && cluster_says == expected, "its %s by [%f]: it says [%f], a cluster [%f], not [%f]",
                neuron_steer_names[by.what], by.weight, says, cluster_says, expected);
        }
        neuron_remove(world, steers);
        zox_tst_check(!zox_has(small, NeuronSteers) && !zox_has(cluster, NeuronSteered), "one that's gone still steers");
        for (int frame = 0; frame < 2; frame++) {
            neural_frame(world);
        }
        zox_tst_check(neuron_signal(world, small, 0) == 1.25f && neuron_signal(world, cluster, 0) == 1.25f, "steered no more it says [%f]",
            neuron_signal(world, small, 0));
        zox_delete(brain);
    }
}

// a cluster of one that counts its frames: it hears itself and adds 1
static entity neural_counting_cluster(ecs* world, entity brain, float attention) {
    const entity e = spawn_cluster(world, prefab_cluster, brain);
    const int ends = 1;
    const uint hears = 0;
    const float weight = 1;
    cluster_wire(world, e, &ends, 1, &hears, &weight, NULL, 0);
    cluster_set_neuron(world, e, 0, (neuron_settings) { .bias = 1 });
    zox_setv(e, ClusterAttention, attention);
    return e;
}

// tst: cluster_attention, the clusters that matter run and the rest hold what they said
//  - four clusters that count their frames, room for one: the loudest runs, one that calls for less gets a turn now and then, one that
//    doesn't call never, till it's steered: then it's the one
//  - what hears a resting one goes on hearing what it last said
static void cluster_attention_check(ecs* world) {
    const entity brain = spawn_brain(world, prefab_brain);
    zox_setv(brain, BrainAttention, 1);
    const entity asks = neural_sensor(world, brain);
    const float attention[] = { 0.8f, 0.2f, 0, 0 };
    entity clusters[4];
    entity hearers[4];
    for (int i = 0; i < 4; i++) {
        clusters[i] = neural_counting_cluster(world, brain, attention[i]);
        hearers[i] = neural_hearer(world, brain, clusters[i], 1);
    }
    neuron_steer_by(world, clusters[2], asks, 0, neuron_steer_attention, 1);
    const int settle = 4;
    int frames[2][4] = { { 0 } };
    int took = 0;
    for (int frame = 0; frame < settle + 600; frame++) {
        const byte asked = frame >= settle + 300;
        zox_setm(asks, NeuronSense, asked);
        float before[4];
        for (int i = 0; i < 4; i++) {
            before[i] = neuron_signal(world, clusters[i], 0);
        }
        neural_frame(world);
        int ran = 0;
        for (int i = 0; i < 4 && frame >= settle; i++) {
            const byte runs = neuron_signal(world, clusters[i], 0) == before[i] + 1;
            zox_tst_check(runs || neuron_signal(world, clusters[i], 0) == before[i], "one that rests went from [%f] to [%f]", before[i],
                neuron_signal(world, clusters[i], 0));
            zox_tst_check(neuron_signal(world, hearers[i], 0) == before[i], "a rested one is heard as [%f] not [%f]",
                neuron_signal(world, hearers[i], 0), before[i]);
            ran += runs;
            frames[asked][i] += runs;
        }
        zox_tst_check(frame < settle || ran == 1, "[%i] ran in frame [%i]", ran, frame);
        took += asked && !frames[1][2];
    }
    zox_log("[tst] [metric] cluster_attention, of 300 frames each ran [%i %i %i %i], then one is asked for [%i %i %i %i], [%i] frames later",
        frames[0][0], frames[0][1], frames[0][2], frames[0][3], frames[1][0], frames[1][1], frames[1][2], frames[1][3], took);
    zox_tst_check(frames[0][0] > 200 && frames[0][1] > 0 && !frames[0][2] && !frames[0][3], "the loudest didn't run most");
    zox_tst_check(took < 6 && frames[1][2] > 150 && frames[1][0] > 0 && !frames[1][3], "the one asked for didn't run most");
    zox_setm(brain, BrainAttention, 0);
    for (int frame = 0; frame < 4; frame++) {
        neural_frame(world);
    }
    int rests = 0;
    for (int i = 0; i < 4; i++) {
        rests += zox_has(clusters[i], ClusterRests) << i;
    }
    zox_tst_check(rests == 8, "with room for all those that rest are [%i]", rests);
    zox_delete(brain);
}
