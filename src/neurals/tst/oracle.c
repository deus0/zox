// tst: neural_oracle, random brains against a second, plain way to work them out
//  - every neuron, link, memory, activation and regulator in double precision, straight from doc/modules/neurals.md
//  - signals: every neuron's, each tick
//  - credit: a trace is how much its weight moves the chosen action's chance, measured by nudging the weight both ways
//  - learning: a rewarded weight moves by its rate times the reward times its credit
//  - a nudge crossing a kink (relu at 0, a threshold, a limit) has no slope to compare, it's counted and skipped
enum {
    neural_oracle_nodes = 24, neural_oracle_edges = 160, neural_oracle_mods = 12, neural_oracle_inputs = 4,
    neural_oracle_outputs = 3, neural_oracle_ticks = 6, neural_oracle_graphs = 400,
};

typedef struct {
    neural_group groups[neural_oracle_nodes];
    int ends[neural_oracle_nodes];
    neural_connection edges[neural_oracle_edges];
    neural_memory memory[neural_oracle_nodes];
    neural_activation activations[neural_oracle_nodes];
    neural_modulator mods[neural_oracle_mods];
    int cluster[neural_oracle_nodes];       // its cluster's first neuron, or -1
    int group_count, edge_count, memory_count, activation_count, mod_count;
} neural_oracle;

typedef struct {
    double signal, credit, weight;          // the furthest off each was
    int credits, zeros, kinks, moved;
} neural_oracle_result;

static float neural_oracle_random(uint* seed, float limit) {
    return limit * (seed_next_range(seed, 0, 2001) - 1000) / 1000.0f;
}

static void neural_oracle_add_neuron(neural_oracle* o, uint* seed, int id, int cluster) {
    o->cluster[id] = cluster;
    if (id >= neural_oracle_inputs) {
        const int links = seed_next_range(seed, 1, 7);
        for (int i = 0; i < links; i++) {
            const byte delayed = seed_next_range(seed, 0, 4) == 0;
            const uint source = seed_next_range(seed, 0, delayed ? neural_oracle_nodes : id);
            o->edges[o->edge_count++] = (neural_connection) {
                delayed ? neural_delayed_bit | source : source, neural_oracle_random(seed, 1) };
        }
        if (seed_next_range(seed, 0, 3) == 0) {
            o->memory[o->memory_count++] = (neural_memory) { id, fabsf(neural_oracle_random(seed, 1)),
                fabsf(neural_oracle_random(seed, 0.1f)) };
        }
        if (seed_next_range(seed, 0, 2)) {
            o->activations[o->activation_count++] = (neural_activation) { id, neural_oracle_random(seed, 0.5f),
                seed_next_range(seed, 0, 3) };
        }
    }
    o->ends[id] = o->edge_count;
}

// inputs, then clusters and single neurons, then outputs
static void neural_oracle_make(neural_oracle* o, uint seed) {
    *o = (neural_oracle) { 0 };
    const int outputs = neural_oracle_nodes - neural_oracle_outputs;
    int id = 0;
    while (id < neural_oracle_nodes) {
        const byte input = id < neural_oracle_inputs;
        const byte output = id >= outputs;
        const byte packed = !input && !output && seed_next_range(&seed, 0, 3) > 0;
        const int count = packed ? int_min(seed_next_range(&seed, 1, 6), outputs - id) : 1;
        o->groups[o->group_count++] = (neural_group) { count,
            input ? neural_input : output ? neural_output : packed ? neural_cluster : neural_individual };
        const int first = id;
        for (; id < first + count; id++) {
            neural_oracle_add_neuron(o, &seed, id, packed ? first : -1);
        }
    }
    for (; o->mod_count < neural_oracle_mods; o->mod_count++) {
        const int target = seed_next_range(&seed, neural_oracle_inputs, neural_oracle_nodes);
        const byte whole = o->cluster[target] >= 0 && seed_next_range(&seed, 0, 2);
        o->mods[o->mod_count] = (neural_modulator) { seed_next_range(&seed, 0, neural_oracle_nodes),
            whole ? neural_mod_cluster_bit | (uint) o->cluster[target] : (uint) target,
            neural_oracle_random(&seed, 0.5f), seed_next_range(&seed, 0, neural_mod_attention) };
    }
}

static double neural_oracle_clamp(double value, double low, double high) {
    return value < low ? low : value > high ? high : value;
}

// what the regulators of a neuron and of its cluster add to one of its properties, from last tick's signals
static double neural_oracle_delta(const neural_oracle* o, const double* before, int id, neural_mod_property property) {
    double delta = 0;
    for (int i = 0; i < o->mod_count; i++) {
        const neural_modulator mod = o->mods[i];
        const byte mine = mod.target & neural_mod_cluster_bit
            ? o->cluster[id] == (int) (mod.target & ~neural_mod_cluster_bit) : mod.target == (uint) id;
        if (mine && mod.property == property) {
            delta += before[mod.source] * mod.weight;
        }
    }
    return delta;
}

static double neural_oracle_neuron(const neural_oracle* o, const double* before, int id, double sum) {
    double persistence = 0;
    double threshold = 0;
    int kind = neural_activation_linear;
    for (int i = 0; i < o->activation_count; i++) {
        if (o->activations[i].neuron == (uint) id) {
            sum += o->activations[i].bias;
            kind = o->activations[i].kind;
        }
    }
    for (int i = 0; i < o->memory_count; i++) {
        if (o->memory[i].neuron == (uint) id) {
            persistence = o->memory[i].persistence;
            threshold = o->memory[i].threshold;
        }
    }
    const double limit = neural_activation_limit;
    sum *= neural_oracle_clamp(1 + neural_oracle_delta(o, before, id, neural_mod_sensitivity), 0, 4);
    sum += neural_oracle_clamp(neural_oracle_delta(o, before, id, neural_mod_excitation), -limit, limit);
    persistence = neural_oracle_clamp(persistence + neural_oracle_delta(o, before, id, neural_mod_persistence), 0, 1);
    threshold = neural_oracle_clamp(threshold + neural_oracle_delta(o, before, id, neural_mod_threshold), 0, limit);
    sum += persistence * before[id];
    sum *= neural_oracle_clamp(1 + neural_oracle_delta(o, before, id, neural_mod_activity), 0, 1);
    sum = neural_oracle_clamp(sum, -limit, limit);
    const double value = kind == neural_activation_relu ? fmax(0, sum) : kind == neural_activation_tanh ? tanh(sum) : sum;
    return fabs(value) < threshold ? 0 : value;
}

static void neural_oracle_tick(const neural_oracle* o, const double* weights, const double* before,
    const float* inputs, double* now)
{
    for (int id = 0; id < neural_oracle_inputs; id++) {
        now[id] = inputs[id];
    }
    int edge = 0;
    for (int id = neural_oracle_inputs; id < neural_oracle_nodes; id++) {
        double sum = 0;
        for (; edge < o->ends[id]; edge++) {
            const uint source = o->edges[edge].source;
            sum += weights[edge] * (source & neural_delayed_bit ? before[source & ~neural_delayed_bit] : now[source]);
        }
        now[id] = neural_oracle_neuron(o, before, id, sum);
    }
}

// the log of an action's chance, by its output's score against them all
static double neural_oracle_log_chance(const double* now, int action) {
    const double* scores = now + neural_oracle_nodes - neural_oracle_outputs;
    double total = 0;
    for (int i = 0; i < neural_oracle_outputs; i++) {
        total += exp(scores[i] - scores[action]);
    }
    return -log(total);
}

static entity neural_oracle_spawn(ecs* world, const neural_oracle* o) {
    const entity brain = spawn_neural_brain_with_modulation(world, o->groups, o->group_count, o->ends, neural_oracle_nodes,
        o->edges, o->edge_count, o->memory, o->memory_count, o->mods, o->mod_count);
    if (!brain) {
        return 0;
    }
    int slots[neural_oracle_edges];
    for (int i = 0; i < neural_oracle_edges; i++) {
        slots[i] = i;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    byte good = neural_set_activations(world, brain, o->activations, o->activation_count) &&
        neural_enable_plasticity(world, brain, slots, zox_get(brain, NeuralConnections)->length) &&
        neural_set_learning_rate(world, brain, 0.25f);
    for (int i = 0; i < o->group_count; i++) {
        const entity e = children.value[i];
        if (o->groups[i].kind == neural_cluster) {
            good &= neural_enable_plasticity(world, e, slots, zox_get(e, NeuralConnections)->length);
        }
    }
    return good ? brain : 0;
}

// a link's credit and weight in the brain, by its order in the graph
static void neural_oracle_link(ecs* world, entity brain, const neural_oracle* o, int link, float* credit, float* weight) {
    const ordered_children children = zox_get_ordered_children(world, brain);
    int first = 0;
    int id = 0;
    int single = 0;
    for (int i = 0; i < o->group_count; i++) {
        id += o->groups[i].count;
        const int end = o->ends[id - 1];
        const byte packed = o->groups[i].kind == neural_cluster;
        if (link < end) {
            const entity owner = packed ? children.value[i] : brain;
            const int slot = link - first + (packed ? 0 : single);
            *credit = zox_get(owner, NeuralTraces)->value[slot].value;
            *weight = zox_get(owner, NeuralConnections)->weights[slot];
            return;
        }
        single += packed ? 0 : end - first;
        first = end;
    }
}

// each link's credit and new weight, the action taken and rewarded
static void neural_oracle_credits(ecs* world, entity brain, const neural_oracle* o, double* weights, const double* before,
    const float* inputs, int action, float reward, neural_oracle_result* result)
{
    const double step = 0.0000001;
    double now[neural_oracle_nodes];
    neural_oracle_tick(o, weights, before, inputs, now);
    const double middle = neural_oracle_log_chance(now, action);
    int id = 0;
    for (int link = 0; link < o->edge_count; link++) {
        while (link >= o->ends[id]) {
            id++;
        }
        const double weight = weights[link];
        weights[link] = weight + step;
        neural_oracle_tick(o, weights, before, inputs, now);
        const double up = (neural_oracle_log_chance(now, action) - middle) / step;
        weights[link] = weight - step;
        neural_oracle_tick(o, weights, before, inputs, now);
        const double down = (middle - neural_oracle_log_chance(now, action)) / step;
        weights[link] = weight;
        if (fabs(up - down) > 0.001) {
            result->kinks++;
            continue;
        }
        float credit = 0;
        float learned = 0;
        neural_oracle_link(world, brain, o, link, &credit, &learned);
        const double rate = neural_oracle_clamp(0.25 + neural_oracle_delta(o, before, id, neural_mod_rate), 0, 1);
        const double expected = neural_oracle_clamp(weight + rate * reward * credit, -8, 8);
        result->credit = fmax(result->credit, fabs(credit - (up + down) / 2) / fmax(1, fabs(up)));
        result->weight = fmax(result->weight, fabs(learned - expected));
        result->credits++;
        result->zeros += up == 0;
        result->moved += expected != weight;
    }
}

static byte neural_oracle_graph(ecs* world, uint index, neural_oracle_result* result) {
    neural_oracle o;
    uint seed = seed_stream(9127, index + 1);
    neural_oracle_make(&o, seed);
    const entity brain = neural_oracle_spawn(world, &o);
    if (!brain) {
        return 0;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    double weights[neural_oracle_edges];
    double before[neural_oracle_nodes];
    double now[neural_oracle_nodes] = { 0 };
    float inputs[neural_oracle_inputs];
    float chances[neural_oracle_outputs];
    for (int i = 0; i < o.edge_count; i++) {
        weights[i] = o.edges[i].weight;
    }
    byte good = 1;
    for (int tick = 0; tick < neural_oracle_ticks; tick++) {
        for (int i = 0; i < neural_oracle_inputs; i++) {
            inputs[i] = neural_oracle_random(&seed, 1);
            zox_setm(children.value[i], Signal, inputs[i]);
        }
        memcpy(before, now, sizeof(before));
        neural_oracle_tick(&o, weights, before, inputs, now);
        good &= neural_action_probabilities(world, brain, chances, neural_oracle_outputs);
        const float* signals = zox_get(brain, NeuralSignals)->value;
        for (int i = 0; i < neural_oracle_nodes; i++) {
            result->signal = fmax(result->signal, fabs(signals[i] - now[i]) / fmax(1, fabs(now[i])));
        }
    }
    const int action = index % neural_oracle_outputs;
    const float reward = index % 2 ? 1 : -1;
    good &= neural_record_action(world, brain, chances, neural_oracle_outputs, action);
    neural_apply_reward(world, brain, reward);
    neural_oracle_credits(world, brain, &o, weights, before, inputs, action, reward, result);
    zox_delete(brain);
    return good;
}

static void neural_oracle_check(ecs* world) {
    neural_oracle_result result = { 0 };
    byte good = 1;
    for (uint i = 0; i < neural_oracle_graphs && good; i++) {
        good = neural_oracle_graph(world, i, &result);
    }
    zox_log("[tst] neural oracle: [%i] graphs, signals off by [%.9f], [%i] credits ([%i] of them 0) off by [%.9f], "
        "[%i] at a kink, [%i] weights moved, off by [%.9f]", neural_oracle_graphs, result.signal, result.credits,
        result.zeros, result.credit, result.kinks, result.moved, result.weight);
    zox_tst_check(good, "a random brain didn't spawn, decide or take its reward");
    zox_tst_check(result.signal < 0.00001, "signals are off by %f", result.signal);
    zox_tst_check(result.credits > 10000 && result.credit < 0.0001, "[%i] credits, off by %f", result.credits, result.credit);
    zox_tst_check(result.moved > 1000 && result.weight < 0.000001, "[%i] weights moved, off by %f", result.moved, result.weight);
}
