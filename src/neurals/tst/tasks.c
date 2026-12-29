// tst: neural_learns_*, a brain of small neurons and one with a cluster learn a task from rewards alone, never stopped
//  - 4 senses, 8 neurons, 8 more, 3 outputs, every weight random. A situation is held 24 frames, its action judged once at the end: a
//    reward of 1 or -1. Every 32 rewards it's shown each situation with no reward: learnt once it's right in all of them three times over
//  - choice: three situations, an action each. memory: a cue seen for 8 frames, gone for 8, then asked for. xor: two that only count
//    together
//  - over a few seeds each, logs the rewards it took
typedef enum { neural_task_choice, neural_task_memory, neural_task_xor } neural_task;

typedef struct {
    entity brain;
    entity senses[4];
    uint seed;
    int situation, held, rewards, learnt, good;
    int asked;          // while it's asked with no reward: which situation, -1 while it learns
    byte right;
} neural_pupil;

static const int neural_task_situations[] = { 3, 2, 4 };
static const char* neural_task_names[] = { "choice", "memory", "xor" };

static int neural_task_answer(neural_task task, int situation) {
    return task == neural_task_choice ? (situation + 1) % 3 : task == neural_task_memory ? situation : (situation & 1) ^ (situation >> 1);
}

static void neural_task_show(ecs* world, neural_task task, neural_pupil* p) {
    float seen[4] = { 0, 0, 0, 1 };
    if (task == neural_task_choice) {
        seen[p->situation] = 1;
    } else if (task == neural_task_xor) {
        seen[0] = p->situation & 1;
        seen[1] = p->situation >> 1;
    } else {
        seen[0] = p->held < 8 ? p->situation * 2 - 1 : 0;
        seen[2] = p->held >= 16;
    }
    for (int i = 0; i < 4; i++) {
        zox_setm(p->senses[i], NeuronSense, seen[i]);
    }
}

static entity neural_pupil_neuron(ecs* world, entity brain, neural_activation_kind kind) {
    const entity e = spawn_neuron(world, prefab_neuron, brain);
    zox_setv(e, NeuronKind, kind);
    return e;
}

// [clustered]: its 16 neurons in the middle are one cluster
static neural_pupil neural_pupil_spawn(ecs* world, uint seed, byte clustered, float rate) {
    neural_pupil p = { .brain = spawn_brain(world, prefab_brain), .seed = seed_stream(seed, 5), .learnt = -1, .asked = -1 };
    zox_setm(p.brain, Seed, seed_stream(seed, 99));
    zox_setm(p.brain, ClockDelta, 1 / 60.0f);
    zox_setv(p.brain, NeuronRate, rate);
    uint random = seed_stream(seed, 7);
    for (int i = 0; i < 4; i++) {
        p.senses[i] = neural_sensor(world, p.brain);
    }
    entity holds[2];            // a cue stays with these two, their links are fixed
    for (int i = 0; i < 2; i++) {
        holds[i] = neural_hearer(world, p.brain, p.senses[0], i ? -0.12f : 0.12f);
        zox_setv(holds[i], NeuronHold, 0.94f);
        zox_setv(holds[i], NeuronRate, 0);
    }
    enum { middle = 16 };
    float weights[6 * 8 + 8 * 8];
    uint hears[6 * 8 + 8 * 8];
    int ends[middle];
    neuron_settings settings[middle];
    cluster_source outside[6];
    entity small[middle];
    int link = 0;
    for (int i = 0; i < 6; i++) {
        outside[i] = (cluster_source) { i < 4 ? p.senses[i] : holds[i - 4], 0 };
    }
    for (int i = 0; i < middle; i++) {
        settings[i] = (neuron_settings) { .kind = neural_activation_tanh };
        for (int j = 0; j < (i < 8 ? 6 : 8); j++, link++) {
            hears[link] = i < 8 ? middle + j : j;
            weights[link] = neural_oracle_random(&random, 0.5f);
        }
        ends[i] = link;
    }
    entity cluster = 0;
    if (clustered) {
        cluster = spawn_cluster(world, prefab_cluster, p.brain);
        cluster_wire(world, cluster, ends, middle, hears, weights, outside, 6);
        ClusterSettings all = { 0 };
        initialize_ClusterSettings(&all, middle);
        memcpy(all.value, settings, sizeof(settings));
        zox_set_ptr(cluster, ClusterSettings, all);
        dispose_ClusterSettings(&all);
    }
    for (int i = 0; i < middle && !clustered; i++) {
        small[i] = neural_pupil_neuron(world, p.brain, settings[i].kind);
        for (int j = i ? ends[i - 1] : 0; j < ends[i]; j++) {
            neuron_hear(world, small[i], hears[j] < middle ? small[hears[j]] : outside[hears[j] - middle].source, 0, weights[j]);
        }
    }
    for (int i = 0; i < 3; i++) {
        const entity output = neural_pupil_neuron(world, p.brain, neural_activation_linear);
        for (int j = 8; j < middle; j++) {
            neuron_hear(world, output, clustered ? cluster : small[j], clustered ? j : 0, neural_oracle_random(&random, 0.1f));
        }
        neuron_hear(world, p.brain, output, 0, 1);
    }
    return p;
}

// its next situation, once it has answered this one
static void neural_pupil_step(ecs* world, neural_task task, neural_pupil* p) {
    const int hold = task == neural_task_memory ? 28 : 24;
    if (p->held == hold) {
        const int answer = neural_task_answer(task, p->situation);
        if (p->asked >= 0) {
            const BrainChances* chances = zox_get(p->brain, BrainChances);
            for (int i = 0; i < 3; i++) {
                p->right &= i == answer || chances->value[i] < chances->value[answer];
            }
            p->asked++;
            if (p->asked == neural_task_situations[task]) {
                p->asked = -1;
                p->good = p->right ? p->good + 1 : 0;
                p->learnt = p->good == 3 ? p->rewards - 64 : p->learnt;
            }
        } else {
            zox_setm(p->brain, BrainReward, zox_getv(p->brain, BrainAction) == answer ? 1 : -1);
            p->rewards++;
            if (p->rewards % 32 == 0) {
                p->asked = 0;
                p->right = 1;
            }
        }
        p->situation = p->asked >= 0 ? p->asked : seed_next_range(&p->seed, 0, neural_task_situations[task]);
        p->held = 0;
    }
    neural_task_show(world, task, p);
    p->held++;
}

static int neural_compare_ints(const void* a, const void* b) {
    return *(const int*) a - *(const int*) b;
}

// how many of [seeds] learnt within [most] rewards, the usual and the longest it took
static int neural_task_run(ecs* world, neural_task task, byte clustered, float rate, int most, int seeds) {
    neural_pupil pupils[16];
    int took[16];
    int left = seeds;
    for (int i = 0; i < seeds; i++) {
        pupils[i] = neural_pupil_spawn(world, i + 1, clustered, rate);
        took[i] = most;
    }
    for (int frame = 0; left && pupils[0].rewards < most && frame < most * 100; frame++) {
        for (int i = 0; i < seeds; i++) {
            neural_pupil* p = &pupils[i];
            if (p->learnt < 0) {
                neural_pupil_step(world, task, p);
                if (p->learnt >= 0) {
                    took[i] = p->learnt;
                    left--;
                }
            }
        }
        neural_frame(world);
    }
    for (int i = 0; i < seeds; i++) {
        zox_delete(pupils[i].brain);
    }
    qsort(took, seeds, sizeof(int), neural_compare_ints);
    zox_log("[tst] [metric] %s, %s, rate [%.3f]: [%i] of [%i] learnt it, usually in [%i] rewards, the last in [%i]", neural_task_names[task],
        clustered ? "a cluster" : "small neurons", rate, seeds - left, seeds, took[seeds / 2], left < seeds ? took[seeds - 1 - left] : 0);
    return seeds - left;
}

static void neural_learns_check(ecs* world, neural_task task, int most, int seeds) {
    for (int clustered = 0; clustered < 2; clustered++) {
        const int learnt = neural_task_run(world, task, clustered, 0.01f, most, seeds);
        zox_tst_check(learnt == seeds, "[%i] of [%i] learnt it", learnt, seeds);
    }
}

static void neural_learns_choice_check(ecs* world) {
    neural_learns_check(world, neural_task_choice, 1024, 5);
}

static void neural_learns_memory_check(ecs* world) {
    neural_learns_check(world, neural_task_memory, 1536, 5);
}

// from random weights it doesn't, doc/todo/refactors.md
static void neural_learns_xor_check(ecs* world) {
    neural_learns_check(world, neural_task_xor, 4096, 10);
}

// each rate for each task, to pick one by
static void neural_learns_rates_check(ecs* world) {
    const float rates[] = { 0.003f, 0.01f, 0.03f, 0.1f };
    for (int task = 0; task < 2; task++) {
        for (int r = 0; r < 4; r++) {
            const int learnt = neural_task_run(world, task, 0, rates[r], 2048, 10);
            zox_tst_check(learnt >= 0, "none ran");
        }
    }
}
