#if defined(__GLIBC__) && !defined(__SANITIZE_ADDRESS__)
#include <malloc.h>
#define neural_has_heap 1
static lint neural_heap(void) {
    const struct mallinfo2 info = mallinfo2();
    return (lint) info.uordblks + (lint) info.hblkhd;
}
#else
#define neural_has_heap 0
static lint neural_heap(void) {
    return 0;
}
#endif

// tst: neural_frames, what brains cost a frame of the running program, its workers and their waits in it
//  - small: 4 senses, 16 neurons, 2 outputs, 54 links, each neuron an entity. mixed: its 16 a cluster
//  - large: 32 senses, 4 clusters of 512, 16 outputs, 66048 links. loose: the same, each neuron an entity
//  - alike: their clusters from one prefab. slow: each thinks 15 times a second
//  - think: signals and the action picked. learn: every link's credit and a reward each frame too. some: one in ten learns
//  - a stopwatch on the main thread before the update and one after it: the frame's own part, so none is logged with no brains
//  - logs the median, average and slowest frame of each in microseconds, and the median a brain and a link; no speed is asserted
//  - zox_neural_frames=mixed: only those that begin so, or mixed_think_1000. Bytes are right only in a fresh program, tables are reused after
//  - run: zox_cores=1 bash bsh/tst.sh neural_frames --release, then without zox_cores for every worker
enum { neural_frames_warm = 40, neural_frames_timed = 101 };

typedef enum { neural_frames_small, neural_frames_mixed, neural_frames_large, neural_frames_loose } neural_frames_kind;

typedef struct {
    const char* name;
    neural_frames_kind kind;
    byte learns;                // 1 all, 10 one in ten
    int count;
    int rate;
    byte alike;
} neural_frames_case;

static const neural_frames_case neural_frames_cases[] = {
    { "none", neural_frames_small, 0, 0 },
    { "small_think", neural_frames_small, 0, 100 },
    { "small_think", neural_frames_small, 0, 1000 },
    { "small_think", neural_frames_small, 0, 10000 },
    { "small_learn", neural_frames_small, 1, 100 },
    { "small_learn", neural_frames_small, 1, 1000 },
    { "small_learn", neural_frames_small, 1, 10000 },
    { "mixed_think", neural_frames_mixed, 0, 100 },
    { "mixed_think", neural_frames_mixed, 0, 1000 },
    { "mixed_think", neural_frames_mixed, 0, 10000 },
    { "mixed_learn", neural_frames_mixed, 1, 100 },
    { "mixed_learn", neural_frames_mixed, 1, 1000 },
    { "mixed_learn", neural_frames_mixed, 1, 10000 },
    { "alike_think", neural_frames_mixed, 0, 1000, 0, 1 },
    { "alike_think", neural_frames_mixed, 0, 10000, 0, 1 },
    { "alike_some", neural_frames_mixed, 10, 1000, 0, 1 },
    { "alike_some", neural_frames_mixed, 10, 10000, 0, 1 },
    { "alike_some_slow", neural_frames_mixed, 10, 1000, 15, 1 },
    { "alike_some_slow", neural_frames_mixed, 10, 10000, 15, 1 },
    { "mixed_some", neural_frames_mixed, 10, 1000 },
    { "mixed_some", neural_frames_mixed, 10, 10000 },
    { "small_think_slow", neural_frames_small, 0, 1000, 15 },
    { "small_think_slow", neural_frames_small, 0, 10000, 15 },
    { "small_learn_slow", neural_frames_small, 1, 1000, 15 },
    { "small_learn_slow", neural_frames_small, 1, 10000, 15 },
    { "mixed_think_slow", neural_frames_mixed, 0, 1000, 15 },
    { "mixed_think_slow", neural_frames_mixed, 0, 10000, 15 },
    { "mixed_learn_slow", neural_frames_mixed, 1, 1000, 15 },
    { "mixed_learn_slow", neural_frames_mixed, 1, 10000, 15 },
    { "alike_think_slow", neural_frames_mixed, 0, 1000, 15, 1 },
    { "alike_think_slow", neural_frames_mixed, 0, 10000, 15, 1 },
    { "large_think", neural_frames_large, 0, 1 },
    { "large_think", neural_frames_large, 0, 16 },
    { "large_learn", neural_frames_large, 1, 1 },
    { "large_learn", neural_frames_large, 1, 16 },
    { "large_alike", neural_frames_large, 0, 16, 0, 1 },
    { "loose_think", neural_frames_loose, 0, 1 },
    { "loose_learn", neural_frames_loose, 1, 1 },
};

static struct {
    entity* brains;
    entity kinds[4];            // a layer's cluster for those alike
    int index, frame, wrong;
    byte learns;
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

static void neural_frames_reward_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_out(BrainReward);
    for (int i = 0; i < it->count; i++) {
        BrainReward_[i].value = neural_frames.learns ? neural_frames.frame % 2 ? 0.06f : -0.05f : 0;
    }
    zox_sys_on_end();
} zoxd_system(neural_frames_reward_system);

enum { neural_large_senses = 32, neural_large_width = 512, neural_large_layers = 4, neural_large_outputs = 16, neural_large_fan = 32 };

// [senses] then [layers] of [width], each a cluster or [loose] small neurons, each neuron hearing [fan] of those in the one before
//  - outputs hear [output_fan] of the last. Clusters of [kinds] are those's, only what they hear is their own
static entity neural_frames_brain(ecs* world, uint seed, int senses, int layers, int width, int fan, int outputs, int output_fan, byte loose, const entity* kinds) {
    const entity brain = spawn_brain(world, prefab_brain);
    const int most = int_max(senses, width);
    entity* before = zox_malloc(most * sizeof(entity));
    entity* layer = zox_malloc(most * sizeof(entity));
    int* ends = zox_malloc(width * sizeof(int));
    uint* hears = zox_malloc(width * fan * sizeof(uint));
    float* weights = zox_malloc(width * fan * sizeof(float));
    cluster_source* outside = zox_malloc(most * sizeof(cluster_source));
    int count = senses;
    for (int i = 0; i < senses; i++) {
        before[i] = neural_sensor(world, brain);
        zox_setm(before[i], NeuronSense, 0.25f * (i + 1));
    }
    byte clustered = 0;
    for (int l = 0; l < layers; l++) {
        for (int i = 0; i < width * fan; i++) {
            hears[i] = width + (i % fan * (count / fan) + seed_next_range(&seed, 0, int_max(1, count / fan))) % count;
            weights[i] = neural_random(&seed, 0.1f);
        }
        for (int i = 0; i < width; i++) {
            ends[i] = (i + 1) * fan;
        }
        for (int i = 0; i < count; i++) {
            outside[i] = (cluster_source) { before[clustered ? 0 : i], clustered ? i : 0 };
        }
        if (loose) {
            for (int i = 0; i < width; i++) {
                layer[i] = spawn_neuron(world, prefab_neuron, brain);
                for (int j = i * fan; j < ends[i]; j++) {
                    neuron_hear(world, layer[i], before[hears[j] - width], 0, weights[j]);
                }
            }
        } else {
            layer[0] = spawn_cluster(world, kinds ? kinds[l] : prefab_cluster, brain);
            if (kinds) {
                cluster_hear_outside(world, layer[0], outside, count);
            } else {
                cluster_wire(world, layer[0], ends, width, hears, weights, outside, count);
            }
            clustered = 1;
        }
        for (int i = 0; i < most; i++) {
            before[i] = layer[clustered ? 0 : i];
        }
        count = width;
    }
    for (int i = 0; i < outputs; i++) {
        const entity output = spawn_neuron(world, prefab_neuron, brain);
        for (int j = 0; j < output_fan; j++) {
            const int from = (i + j) % width;
            neuron_hear(world, output, before[from], clustered ? from : 0, neural_random(&seed, 0.1f));
        }
        neuron_hear(world, brain, output, 0, 1);
    }
    zox_free(before);
    zox_free(layer);
    zox_free(ends);
    zox_free(hears);
    zox_free(weights);
    zox_free(outside);
    return brain;
}

static inline byte neural_frames_is_large(neural_frames_kind kind) {
    return kind == neural_frames_large || kind == neural_frames_loose;
}

static entity neural_frames_spawn(ecs* world, neural_frames_kind kind, byte learns, uint seed, const entity* kinds) {
    const entity brain = neural_frames_is_large(kind) ? neural_frames_brain(world, seed, neural_large_senses, neural_large_layers, neural_large_width, neural_large_fan,
        neural_large_outputs, neural_large_fan, kind == neural_frames_loose, kinds)
        : neural_frames_brain(world, seed, 4, 1, 16, 2, 2, 11, kind == neural_frames_small, kinds);
    if (learns) {
        zox_setv(brain, NeuronRate, 0.01f);
    }
    return brain;
}

// a prefab of a cluster's wiring and weights
static entity neural_frames_kind_of(ecs* world, entity cluster) {
    const entity kind = spawn_cluster(world, prefab_cluster, 0);
    zox_make_prefab(kind);
    zox_set_ptr(kind, ClusterEnds, *zox_get(cluster, ClusterEnds));
    zox_set_ptr(kind, ClusterHears, *zox_get(cluster, ClusterHears));
    zox_set_ptr(kind, ClusterWeights, *zox_get(cluster, ClusterWeights));
    zox_set_ptr(kind, ClusterSignals, *zox_get(cluster, ClusterSignals));
    return kind;
}

static int neural_frames_faster(const void* a, const void* b) {
    const double x = *(const double*) a;
    const double y = *(const double*) b;
    return (x > y) - (x < y);
}

static void neural_frames_report(const neural_frames_case* c) {
    qsort(neural_frames.ms, neural_frames_timed, sizeof(double), neural_frames_faster);
    const double us = neural_frames.ms[neural_frames_timed / 2] * 1000;
    double average = 0;
    for (int i = 0; i < neural_frames_timed; i++) {
        average += neural_frames.ms[i] * 1000 / neural_frames_timed;
    }
    char name[64];
    snprintf(name, sizeof(name), "%s_%i", c->name, c->count);
    zox_tst_perf(name, us, "us");
    if (!c->count) {
        neural_frames.other_allocations = neural_frames.allocations;
    } else {
        const int links = !neural_frames_is_large(c->kind) ? 54
            : (neural_large_width * neural_large_layers + neural_large_outputs) * neural_large_fan;
        zox_log("[tst] [metric] neural_frames %s on [%i] workers: average [%.0f] us, slowest [%.0f] us, [%.0f] ns a brain, [%.2f] ns a link, [%lli] bytes a brain, "
            "[%lli] allocations a frame", name, get_cpu_count(), average, neural_frames.ms[neural_frames_timed - 1] * 1000, us * 1000 / c->count, us * 1000 / c->count / links,
            (long long) neural_frames.heap / c->count, (long long) (neural_frames.allocations - neural_frames.other_allocations) / neural_frames_timed);
    }
}

static byte neural_frames_fixture(ecs* world) {
    neural_frames.brains = zox_malloc(10000 * sizeof(entity));
    zox_time_step = 1 / 60.0;     // frames may be shorter, one in four has to think
    zox_system_1(neural_frames_begin_system, zoxp_octree_read, 0);
    zox_system(neural_frames_reward_system, zoxp_update, [out] neurals.BrainReward);
    zox_system_1(neural_frames_end_system, zoxp_update, 0);
    return 1;
}

// a frame of the case under way, 1 once the last is over
static byte neural_frames_ready(ecs* world) {
    const neural_frames_case* c = &neural_frames_cases[neural_frames.index];
    const char* only = getenv("zox_neural_frames");
    char name[64];
    snprintf(name, sizeof(name), "%s_%i", c->name, c->count);
    if (only && c->count && (strncmp(name, only, strlen(only)) || isdigit(name[strlen(only)]))) {
        neural_frames.index++;
        return neural_frames.index == sizeof(neural_frames_cases) / sizeof(neural_frames_cases[0]);
    }
    const int last = neural_frames_warm + neural_frames_timed;
    if (neural_frames.frame == 0) {
        neural_frames.learns = c->learns;
        neural_frames.heap = neural_heap();
        if (c->alike) {
            const entity first = neural_frames_spawn(world, c->kind, 0, 1, NULL);
            const ordered_children all = zox_get_ordered_children(world, first);
            for (int i = 0, layer = 0; i < all.length; i++) {
                if (zox_has(all.value[i], Cluster)) {
                    neural_frames.kinds[layer++] = neural_frames_kind_of(world, all.value[i]);
                }
            }
            zox_delete(first);
        }
        for (int i = 0; i < c->count; i++) {
            neural_frames.brains[i] = neural_frames_spawn(world, c->kind, c->learns && i % c->learns == 0, i + 1, c->alike ? neural_frames.kinds : NULL);
            if (c->rate) {
                neural_set_rate(world, neural_frames.brains[i], c->rate);
            }
            neural_frames.wrong += !neural_frames.brains[i];
        }
    }
    if (neural_frames.frame == 5) {
        delete_empty_tables(world);     // as after a load
    }
    if (neural_frames.frame == neural_frames_warm) {
        neural_frames.heap = neural_heap() - neural_frames.heap;     // with what learning gave them
        neural_frames.allocations = zox_allocation_count();
    }
    if (neural_frames.frame < last) {
        neural_frames.frame++;
        return 0;
    }
    neural_frames.allocations = zox_allocation_count() - neural_frames.allocations;
    neural_frames_report(c);
    for (int i = 0; i < c->count; i++) {
        const NeuronLinks* outputs = zox_get(neural_frames.brains[i], NeuronLinks);
        neural_frames.wrong += neuron_signal(world, outputs->value[0].source, 0) == 0;     // it did think
        zox_delete(neural_frames.brains[i]);
    }
    for (int i = 0; i < 4; i++) {
        if (neural_frames.kinds[i]) {
            zox_delete(neural_frames.kinds[i]);
            neural_frames.kinds[i] = 0;
        }
    }
    neural_frames.frame = 0;
    neural_frames.index++;
    return neural_frames.index == sizeof(neural_frames_cases) / sizeof(neural_frames_cases[0]);
}

static void neural_frames_check(ecs* world) {
    (void) world;
    zox_tst_check(!neural_frames.wrong, "[%i] brains didn't spawn or think", neural_frames.wrong);
    zox_free(neural_frames.brains);
    zox_time_step = 0;
}

// tst: neural_edit_costs, what a change to a running brain costs, made one at a time between frames
//  - logs the median of 201 of each, in a small brain and in one of clusters of 512 (16384 links each)
enum { neural_edits_timed = 201 };

static void neural_edit_costs_check(ecs* world) {
    static const char* names[] = { "link", "cut", "add", "remove", "rate" };
    for (int kind = neural_frames_small; kind <= neural_frames_large; kind += 2) {
        const entity brain = neural_frames_spawn(world, kind, 1, 5, NULL);
        const ordered_children all = zox_get_ordered_children(world, brain);
        const entity sense = all.value[0];
        const entity into = kind == neural_frames_small ? all.value[8] : all.value[neural_large_senses];
        const entity from = kind == neural_frames_small ? all.value[12] : into;
        double ms[5][neural_edits_timed];
        for (int i = 0; i < neural_edits_timed; i++) {
            double began = get_time_ms();
            if (from == into) {
                cluster_hear(world, into, 9, into, 9, 0.1f);
            } else {
                neuron_hear(world, into, from, 0, 0.1f);
            }
            ms[0][i] = get_time_ms() - began;
            neural_frame(world);
            began = get_time_ms();
            if (from == into) {
                cluster_cut(world, into, 9, into, 9);
            } else {
                neuron_cut(world, into, from, 0);
            }
            ms[1][i] = get_time_ms() - began;
            neural_frame(world);
            began = get_time_ms();
            const entity added = spawn_neuron(world, prefab_neuron, brain);
            neuron_hear(world, added, sense, 0, 0.1f);
            if (from == into) {
                cluster_hear(world, into, 9, added, 0, 0.1f);
            } else {
                neuron_hear(world, into, added, 0, 0.1f);
            }
            ms[2][i] = get_time_ms() - began;
            neural_frame(world);
            began = get_time_ms();
            neuron_remove(world, added);
            ms[3][i] = get_time_ms() - began;
            neural_frame(world);
            // held in one move, on at its new rate in another as long
            began = get_time_ms();
            neural_set_rate(world, brain, i % 2 ? 0 : 15);
            ms[4][i] = get_time_ms() - began;
            for (int j = 0; j < 4; j++) {
                neural_frame(world);
            }
        }
        for (int i = 0; i < 5; i++) {
            char name[64];
            snprintf(name, sizeof(name), "%s_%s", kind == neural_frames_small ? "small" : "cluster", names[i]);
            qsort(ms[i], neural_edits_timed, sizeof(double), neural_frames_faster);
            zox_tst_perf(name, ms[i][neural_edits_timed / 2] * 1000, "us");
        }
        const int links = from == into ? zox_get(into, ClusterWeights)->length : zox_get(into, NeuronLinks)->length;
        zox_tst_check(links == (from == into ? neural_large_width * neural_large_fan : 2), "[%i] links after as many cut as put in", links);
        zox_delete(brain);
    }
}
