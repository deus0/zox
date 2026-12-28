// tst: neural_frames, what brains cost a frame of the running program, its workers and their waits in it
//  - small brains (22 neurons, 54 links) and large ones (2096 neurons, 66048 links), the count in each number's name
//  - think: signals alone. learn: signals, an action sampled, every link's credit, a reward
//  - a stopwatch on the main thread before the update and one after it: the frame's own part, so none is logged with no brains
//  - logs the median frame of each in microseconds, and the same a brain and a link; no speed is asserted
//  - run: zox_cores=1 bash bsh/tst.sh neural_frames --release, then without zox_cores for every worker
enum { neural_frames_warm = 20, neural_frames_timed = 101 };

typedef enum { neural_frames_think, neural_frames_learn } neural_frames_mode;

typedef struct {
    const char* name;
    byte large;
    neural_frames_mode mode;
    int count;
} neural_frames_case;

static const neural_frames_case neural_frames_cases[] = {
    { "none", 0, neural_frames_think, 0 },
    { "small_think", 0, neural_frames_think, 100 },
    { "small_think", 0, neural_frames_think, 1000 },
    { "small_think", 0, neural_frames_think, 10000 },
    { "small_learn", 0, neural_frames_learn, 100 },
    { "small_learn", 0, neural_frames_learn, 1000 },
    { "small_learn", 0, neural_frames_learn, 10000 },
    { "large_think", 1, neural_frames_think, 1 },
    { "large_think", 1, neural_frames_think, 16 },
    { "large_learn", 1, neural_frames_learn, 1 },
    { "large_learn", 1, neural_frames_learn, 16 },
};

static struct {
    entity* brains;
    int index, frame, wrong;
    neural_frames_mode mode;
    double begin, ms[neural_frames_timed];
    lint heap, allocations, other_allocations;   // the engine's own, with no brains
} neural_frames;

static void neural_frames_begin_system(iter* it) {
    zox_sys_on_begin();
    (void) it;
    neural_frames.begin = get_time_ms();
    zox_sys_on_end();
} zoxd_system(neural_frames_begin_system);

static void neural_frames_end_system(iter* it) {
    zox_sys_on_begin();
    (void) it;
    const int frame = neural_frames.frame - neural_frames_warm;
    if (frame >= 0 && frame < neural_frames_timed) {
        neural_frames.ms[frame] = get_time_ms() - neural_frames.begin;
    }
    zox_sys_on_end();
} zoxd_system(neural_frames_end_system);

static void neural_frames_brain_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity e = it->entities[i];
        if (neural_frames.mode == neural_frames_think) {
            neural_evaluate(world, e);
            continue;
        }
        float chances[16];
        const int outputs = zox_get(e, NeuralSignals)->length == neural_test_nodes ? 2 : 16;
        uint seed = seed_stream((uint) e, neural_frames.frame + 1);
        neural_action_probabilities(world, e, chances, outputs);
        const int action = neural_sample_action(chances, outputs, &seed);
        neural_record_action(world, e, chances, outputs, action);
        neural_apply_reward(world, e, action % 2 ? 0.05f : -0.05f);
    }
    zox_sys_on_end();
} zoxd_system(neural_frames_brain_system);

enum {
    neural_large_inputs = 32, neural_large_width = 512, neural_large_layers = 4, neural_large_outputs = 16, neural_large_fan = 32,
    neural_large_nodes = neural_large_inputs + neural_large_width * neural_large_layers + neural_large_outputs,
    neural_large_links = (neural_large_nodes - neural_large_inputs) * neural_large_fan,
};

// 4 clusters of 512, each neuron linked to 32 of the 600 before it, every link learning
static entity neural_large_brain(ecs* world, byte learns) {
    neural_group groups[neural_large_layers + 2] = { { neural_large_inputs, neural_input } };
    for (int i = 1; i <= neural_large_layers; i++) {
        groups[i] = (neural_group) { neural_large_width, neural_cluster };
    }
    groups[neural_large_layers + 1] = (neural_group) { neural_large_outputs, neural_output };
    int* ends = zox_malloc(neural_large_nodes * sizeof(int));
    memset(ends, 0, neural_large_nodes * sizeof(int));
    int* slots = zox_malloc(neural_large_links * sizeof(int));
    neural_connection* edges = zox_malloc(neural_large_links * sizeof(neural_connection));
    uint seed = 77;
    int edge = 0;
    for (int id = neural_large_inputs; id < neural_large_nodes; id++) {
        for (int i = 0; i < neural_large_fan; i++, edge++) {
            edges[edge] = (neural_connection) { id - 1 - seed_next_range(&seed, 0, int_min(id, 600)),
                seed_next_range(&seed, -100, 101) / 1000.0f };
            slots[edge] = edge;
        }
        ends[id] = edge;
    }
    const entity brain = spawn_neural_brain(world, groups, neural_large_layers + 2, ends, neural_large_nodes, edges, edge);
    const ordered_children children = zox_get_ordered_children(world, brain);
    for (int i = 0; i < neural_large_inputs; i++) {
        zox_setv(children.value[i], Signal, i * 0.25f);
    }
    if (learns) {
        neural_enable_plasticity(world, brain, slots, neural_large_outputs * neural_large_fan);
        neural_set_learning_rate(world, brain, 0.01f);
        for (int i = 0; i < neural_large_layers; i++) {
            neural_enable_plasticity(world, children.value[neural_large_inputs + i], slots, neural_large_width * neural_large_fan);
        }
    }
    zox_free(ends);
    zox_free(slots);
    zox_free(edges);
    return brain;
}

static entity neural_frames_spawn(ecs* world, const neural_frames_case* c) {
    const byte learns = c->mode == neural_frames_learn;
    return c->large ? neural_large_brain(world, learns)
        : learns ? neural_test_training_brain(world, neural_fixture_recurrent)
        : neural_test_brain(world, 1, neural_fixture_recurrent);
}

static int neural_frames_faster(const void* a, const void* b) {
    const double x = *(const double*) a;
    const double y = *(const double*) b;
    return (x > y) - (x < y);
}

static void neural_frames_report(const neural_frames_case* c) {
    qsort(neural_frames.ms, neural_frames_timed, sizeof(double), neural_frames_faster);
    const double us = neural_frames.ms[neural_frames_timed / 2] * 1000;
    char name[64];
    snprintf(name, sizeof(name), "%s_%i", c->name, c->count);
    zox_tst_perf(name, us, "us");
    if (!c->count) {
        neural_frames.other_allocations = neural_frames.allocations;
    } else {
        const int links = c->large ? neural_large_links : neural_test_edges;
        zox_log("[tst] [metric] neural_frames %s on [%i] workers: [%.0f] ns a brain, [%.2f] ns a link, [%lli] bytes a brain, "
            "[%lli] allocations a frame", name, get_cpu_count(), us * 1000 / c->count, us * 1000 / c->count / links,
            (long long) neural_frames.heap / c->count, (long long) (neural_frames.allocations - neural_frames.other_allocations) / neural_frames_timed);
    }
}

static byte neural_frames_fixture(ecs* world) {
    neural_frames.brains = zox_malloc(10000 * sizeof(entity));
    zox_system_1(neural_frames_begin_system, zoxp_octree_read, 0);
    zox_system(neural_frames_brain_system, zoxp_update, [none] neurals.Brain);
    zox_system_1(neural_frames_end_system, zoxp_update, 0);
    return 1;
}

// a frame of the case under way, 1 once the last is over
static byte neural_frames_ready(ecs* world) {
    const neural_frames_case* c = &neural_frames_cases[neural_frames.index];
    const int last = neural_frames_warm + neural_frames_timed;
    if (neural_frames.frame == 0) {
        neural_frames.mode = c->mode;
        const lint before = neural_test_heap();
        for (int i = 0; i < c->count; i++) {
            neural_frames.brains[i] = neural_frames_spawn(world, c);
            neural_frames.wrong += !neural_frames.brains[i];
        }
        neural_frames.heap = neural_test_heap() - before;
    }
    if (neural_frames.frame == neural_frames_warm) {
        neural_frames.allocations = zox_allocation_count();
    }
    if (neural_frames.frame < last) {
        neural_frames.frame++;
        return 0;
    }
    neural_frames.allocations = zox_allocation_count() - neural_frames.allocations;
    neural_frames_report(c);
    for (int i = 0; i < c->count; i++) {
        const float signal = zox_get(neural_frames.brains[i], NeuralSignals)->value[neural_test_inputs];
        neural_frames.wrong += signal == 0;     // it did think
        zox_delete(neural_frames.brains[i]);
    }
    neural_frames.frame = 0;
    neural_frames.index++;
    return neural_frames.index == sizeof(neural_frames_cases) / sizeof(neural_frames_cases[0]);
}

static void neural_frames_check(ecs* world) {
    (void) world;
    zox_tst_check(!neural_frames.wrong, "[%i] brains didn't spawn or think", neural_frames.wrong);
    zox_free(neural_frames.brains);
}
