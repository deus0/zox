// a brain in text: the lines that make it (dbg/lines.c does each), what it's doing after a #
//  - a neuron goes by its place in [numbers], one of a cluster's as 10.3
//  - all: each neuron of a large cluster and every digit of a weight, to read back the same
//  - its signals are a side's: this frame's once all has run (neural_now), last frame's before that
const char* const neural_kind_names[] = { "linear", "relu", "tanh" };
static const char* neuron_steer_names[] = { "sense", "excite", "threshold", "hold", "rate", "activity", "attention" };
#define brain_write_most 32     // neurons in a cluster written out one by one, unless it's all wanted

int brain_number_of(const BrainNumbers* numbers, entity e) {
    for (int i = 0; i < numbers->length; i++) {
        if (numbers->value[i] == e) {
            return i;
        }
    }
    return -1;
}

// a number for each of its neurons that has none yet, i.e. grown since
void brain_number_neurons(ecs* world, entity brain, BrainNumbers* numbers) {
    if (!numbers->length) {
        add_to_BrainNumbers(numbers, brain);
    }
    const ordered_children all = zox_get_ordered_children(world, brain);
    for (int i = 0; i < all.length; i++) {
        if (brain_number_of(numbers, all.value[i]) < 0) {
            add_to_BrainNumbers(numbers, all.value[i]);
        }
    }
}

static void brain_write_settings(neuron_settings settings, FILE* stream) {
    if (settings.kind != neural_activation_linear) {
        fprintf(stream, " %s", neural_kind_names[settings.kind]);
    }
    if (settings.bias) {
        fprintf(stream, " bias %g", settings.bias);
    }
    if (settings.hold) {
        fprintf(stream, " hold %g", settings.hold);
    }
    if (settings.threshold) {
        fprintf(stream, " threshold %g", settings.threshold);
    }
}

static void brain_write_heard(ecs* world, const BrainNumbers* numbers, entity source, int index, FILE* stream) {
    fprintf(stream, " %i", brain_number_of(numbers, source));
    if (zox_has(source, Cluster)) {
        fprintf(stream, ".%i", index);
    }
}

// as it's written: one faded to nothing has no sign
static inline float brain_trace(const NeuronTraces* traces, int link) {
    const float trace = traces && link < traces->length ? traces->value[link] : 0;
    return fabsf(trace) < 0.0005f ? 0 : trace;
}

static void brain_write_neuron(ecs* world, entity e, int number, byte side, FILE* stream) {
    fprintf(stream, "neuron %i", number);
    brain_write_settings((neuron_settings) {
        .bias = zox_has(e, NeuronBias) ? zox_getv(e, NeuronBias) : 0,
        .hold = zox_has(e, NeuronHold) ? zox_getv(e, NeuronHold) : 0,
        .threshold = zox_has(e, NeuronThreshold) ? zox_getv(e, NeuronThreshold) : 0,
        .kind = zox_has(e, NeuronKind) ? zox_getv(e, NeuronKind) : neural_activation_linear,
    }, stream);
    if (zox_has(e, NeuronRate)) {
        fprintf(stream, " rate %g", zox_getv(e, NeuronRate));
    }
    if (zox_has(e, NeuronSense)) {
        fprintf(stream, " sense %g", zox_getv(e, NeuronSense));
    }
    fprintf(stream, "  # says %.3f\n", neuron_signal_on(world, e, 0, side));
}

static void brain_write_neuron_links(ecs* world, entity e, int number, const BrainNumbers* numbers, byte all, FILE* stream) {
    const NeuronLinks* links = zox_get(e, NeuronLinks);
    const NeuronTraces* traces = zox_get(e, NeuronTraces);
    for (int i = 0; i < links->length; i++) {
        const neuron_link link = links->value[i];
        if (zox_alive(link.source)) {
            fprintf(stream, "hear %i", number);
            brain_write_heard(world, numbers, link.source, link.index, stream);
            fprintf(stream, " %.*g  # trace %.3f\n", all ? 9 : 4, link.weight, brain_trace(traces, i));
        } else {
            fprintf(stream, "# %i hears one that's gone\n", number);
        }
    }
}

static inline byte brain_writes_whole(ecs* world, entity e, byte all) {
    return all || zox_get(e, ClusterEnds)->length <= brain_write_most;
}

static void brain_write_cluster(ecs* world, entity e, int number, byte side, byte all, FILE* stream) {
    const ClusterEnds* ends = zox_get(e, ClusterEnds);
    const ClusterWeights* weights = zox_get(e, ClusterWeights);
    const ClusterSettings* settings = zox_get(e, ClusterSettings);
    const NeuronTraces* traces = zox_get(e, NeuronTraces);
    fprintf(stream, "cluster %i %i", number, ends->length);
    if (zox_has(e, NeuronRate)) {
        fprintf(stream, " rate %g", zox_getv(e, NeuronRate));
    }
    if (zox_has(e, ClusterAttention)) {
        fprintf(stream, " attention %g", zox_getv(e, ClusterAttention));
    }
    if (zox_has(e, ThinkRate)) {
        fprintf(stream, " thinks %i", zox_getv(e, ThinkRate));
    }
    float least = 0, most = 0, heaviest = 0, trace = 0;
    for (int i = 0; i < ends->length; i++) {
        const float said = neuron_signal_on(world, e, i, side);
        least = i ? fminf(least, said) : said;
        most = i ? fmaxf(most, said) : said;
    }
    for (int i = 0; i < weights->length; i++) {
        heaviest = fmaxf(heaviest, fabsf(weights->value[i]));
        trace = fmaxf(trace, fabsf(brain_trace(traces, i)));
    }
    fprintf(stream, "  # %i links, says %.3f to %.3f, heaviest %.3f, largest trace %.3f%s\n", weights->length, least, most, heaviest, trace,
        zox_has(e, ClusterRests) ? ", rests" : "");
    for (int i = 0; settings && brain_writes_whole(world, e, all) && i < ends->length; i++) {
        fprintf(stream, "neuron %i.%i", number, i);
        brain_write_settings(settings->value[i], stream);
        fprintf(stream, "  # says %.3f\n", neuron_signal_on(world, e, i, side));
    }
}

static void brain_write_cluster_links(ecs* world, entity e, int number, const BrainNumbers* numbers, byte all, FILE* stream) {
    const ClusterEnds* ends = zox_get(e, ClusterEnds);
    const ClusterHears* hears = zox_get(e, ClusterHears);
    const ClusterWeights* weights = zox_get(e, ClusterWeights);
    const ClusterOutside* outside = zox_get(e, ClusterOutside);
    const NeuronTraces* traces = zox_get(e, NeuronTraces);
    for (int i = 0, link = 0; i < ends->length; i++) {
        for (; link < ends->value[i]; link++) {
            const int from = hears->value[link];
            const cluster_source heard = from < ends->length ? (cluster_source) { e, from } : outside->value[from - ends->length];
            if (!zox_alive(heard.source)) {
                fprintf(stream, "# %i.%i hears one that's gone\n", number, i);
                continue;
            }
            fprintf(stream, "hear %i.%i", number, i);
            brain_write_heard(world, numbers, heard.source, heard.index, stream);
            fprintf(stream, " %.*g  # trace %.3f\n", all ? 9 : 4, weights->value[link], brain_trace(traces, link));
        }
    }
}

static void brain_write_steers(ecs* world, entity e, int number, const BrainNumbers* numbers, FILE* stream) {
    const NeuronSteers* steers = zox_get(e, NeuronSteers);
    for (int i = 0; steers && i < steers->length; i++) {
        const neuron_steering by = steers->value[i];
        if (zox_alive(by.source)) {
            fprintf(stream, "steer %i", number);
            brain_write_heard(world, numbers, by.source, by.index, stream);
            fprintf(stream, " %s %.9g  # by %.3f\n", neuron_steer_names[by.what], by.weight, zox_get(e, NeuronSteered)->value[by.what]);
        }
    }
}

// neurons first and what they hear after, so it can be read back whatever hears what
void write_brain(ecs* world, entity brain, const BrainNumbers* numbers, byte side, byte all, FILE* stream) {
    const BrainChances* chances = zox_get(brain, BrainChances);
    const NeuronLinks* outputs = zox_get(brain, NeuronLinks);
    fprintf(stream, "brain rate %g fade %g curious %g pace %g", zox_has(brain, NeuronRate) ? zox_getv(brain, NeuronRate) : 0,
        zox_getv(brain, TraceFade), zox_getv(brain, BrainCurious), zox_getv(brain, Rate));
    if (zox_has(brain, ThinkRate)) {
        fprintf(stream, " thinks %i", zox_getv(brain, ThinkRate));
    }
    if (zox_has(brain, BrainAttention)) {
        fprintf(stream, " attention %i", zox_getv(brain, BrainAttention));
    }
    if (zox_has(brain, BrainRoom)) {
        fprintf(stream, " room %i wait %g", zox_getv(brain, BrainRoom), zox_getv(brain, GrowthWait));
    }
    fprintf(stream, "  # action %i of", zox_getv(brain, BrainAction));
    for (int i = 0; i < chances->length; i++) {
        fprintf(stream, " %.3f", chances->value[i]);
    }
    fprintf(stream, ", last reward %+.3f past the usual %.3f\n", zox_get(brain, BrainRewarded)->value[side], zox_getv(brain, BrainUsual));
    if (zox_has(brain, Pendulum)) {
        brain_write_pendulum(world, brain, stream);
    }
    for (int i = 1; i < numbers->length; i++) {
        const entity e = numbers->value[i];
        if (zox_alive(e) && zox_has(e, Cluster)) {
            brain_write_cluster(world, e, i, side, all, stream);
        } else if (zox_alive(e)) {
            brain_write_neuron(world, e, i, side, stream);
        }
    }
    for (int i = 1; i < numbers->length; i++) {
        const entity e = numbers->value[i];
        if (!zox_alive(e)) {
            continue;
        }
        if (!zox_has(e, Cluster)) {
            brain_write_neuron_links(world, e, i, numbers, all, stream);
        } else if (brain_writes_whole(world, e, all)) {
            brain_write_cluster_links(world, e, i, numbers, all, stream);
        }
        brain_write_steers(world, e, i, numbers, stream);
    }
    for (int i = 0; i < outputs->length; i++) {
        if (zox_alive(outputs->value[i].source)) {
            fprintf(stream, "act");
            brain_write_heard(world, numbers, outputs->value[i].source, outputs->value[i].index, stream);
            fprintf(stream, " %g\n", outputs->value[i].weight);
        }
    }
}
