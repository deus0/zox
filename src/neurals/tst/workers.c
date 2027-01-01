// tst: neuron_workers, brains think and learn the same on every worker of the running program as on one thread
//  - 2 brains of 1024 neurons that hear any others, loops and all, and of 24 clusters of 64, so each brain is on every worker
//  - 30 frames by the program, rewarded and punished in turns, then the same brains again by hand: every signal and weight the same
enum {
    neural_workers_brains = 2, neural_workers_neurons = 1024, neural_workers_clusters = 24, neural_workers_frames = 30,
};
static struct {
    entity brains[neural_workers_brains];
    double signals, weights;            // summed up in order, the program's
    int frame;
} neural_workers;

static void neural_workers_spawn(ecs* world) {
    for (int b = 0; b < neural_workers_brains; b++) {
        uint seed = seed_stream(31, b + 1);
        const entity brain = neural_workers.brains[b] = spawn_brain(world, prefab_brain);
        zox_setm(brain, Rate, 0.0001f);     // one draw: the program's frames aren't all as long
        zox_setv(brain, NeuronRate, 0.01f);
        entity all[neural_workers_neurons];
        for (int i = 0; i < neural_workers_neurons; i++) {
            all[i] = spawn_neuron(world, prefab_neuron, brain);
            zox_setv(all[i], NeuronKind, neural_activation_tanh);
            zox_setv(all[i], NeuronBias, neural_random(&seed, 0.5f));
        }
        for (int i = 0; i < neural_workers_neurons * 4; i++) {
            neuron_hear(world, all[i % neural_workers_neurons], all[seed_next_range(&seed, 0, neural_workers_neurons)], 0,
                neural_random(&seed, 1));
        }
        entity before = all[0];
        for (int i = 0; i < neural_workers_clusters; i++) {
            const entity sources[] = { all[i], all[i + 200], before };
            before = neural_random_cluster(world, brain, &seed, sources, 3, 64, NULL);
            neuron_hear(world, all[i * 30], before, i, 1);
        }
        for (int i = 0; i < 4; i++) {
            neuron_hear(world, brain, all[i * 30], 0, 1);
        }
    }
    // one goes by a pace, that thinks every frame: its rows have to be on the same workers too
    const entity pace = zox_new();
    zox_set(pace, PaceBeat, { .does = { pace_thinks, pace_thinks }, .frames = { 1, 1 } });
    brain_go_by(world, neural_workers.brains[1], pace, 0);
    zox_run(world, zox_id(neuron_listeners_system));    // what they learn by is there from the first frame, by the program or by hand
}

static void neural_workers_reward(ecs* world, int frame) {
    for (int b = 0; b < neural_workers_brains; b++) {
        zox_setm(neural_workers.brains[b], BrainReward, frame % 7 == 3 ? 1 : frame % 5 == 2 ? -1 : 0);
    }
}

static void neural_workers_sum(ecs* world, double* signals, double* weights) {
    *signals = *weights = 0;
    for (int b = 0; b < neural_workers_brains; b++) {
        const ordered_children all = zox_get_ordered_children(world, neural_workers.brains[b]);
        for (int i = 0; i < all.length; i++) {
            const NeuronLinks* links = zox_get(all.value[i], NeuronLinks);
            const ClusterWeights* clustered = zox_get(all.value[i], ClusterWeights);
            const int count = links ? links->length : clustered->length;
            for (int j = 0; j < count; j++) {
                *weights = *weights * 0.999 + (links ? links->value[j].weight : clustered->value[j]);
            }
            for (int j = 0; j < (links ? 1 : 64); j++) {
                *signals = *signals * 0.999 + neuron_signal(world, all.value[i], j);
            }
        }
    }
}

static byte neuron_workers_fixture(ecs* world) {
    neural_workers_spawn(world);
    neural_workers_reward(world, 0);
    return 1;
}

static byte neuron_workers_ready(ecs* world) {
    neural_workers.frame++;
    neural_workers_reward(world, neural_workers.frame);
    return neural_workers.frame == neural_workers_frames;
}

static void neuron_workers_check(ecs* world) {
    zox_run_count++;        // to read what was said in the frame it's in
    neural_workers_sum(world, &neural_workers.signals, &neural_workers.weights);
    for (int b = 0; b < neural_workers_brains; b++) {
        zox_delete(neural_workers.brains[b]);
    }
    double signals;
    double weights;
    double unlearnt;
    neural_workers_spawn(world);
    neural_workers_sum(world, &signals, &unlearnt);
    for (int frame = 0; frame < neural_workers_frames; frame++) {
        neural_workers_reward(world, frame);
        neural_frame(world);
    }
    neural_workers_sum(world, &signals, &weights);
    for (int b = 0; b < neural_workers_brains; b++) {
        zox_delete(neural_workers.brains[b]);
    }
    zox_tst_check(signals == neural_workers.signals && signals != 0, "signals come to [%f] on [%i] workers and [%f] on one",
        neural_workers.signals, get_cpu_count(), signals);
    zox_tst_check(weights == neural_workers.weights && weights != unlearnt, "weights come to [%f] on [%i] workers and [%f] on one, [%f] unlearnt",
        neural_workers.weights, get_cpu_count(), weights, unlearnt);
}
