// a line of a brain's text done to it, by the functions a game uses (what each line is: doc/engine/tools.md#brain)
//  - 0 if it makes no sense, and then nothing of it is done
typedef struct {
    int first, last;            // numbers
    int from, to;               // which of a cluster's, -1 all of it
} brain_range;

static inline entity brain_numbered(ecs* world, const BrainNumbers* numbers, int number) {
    const entity e = number > 0 && number < numbers->length ? numbers->value[number] : 0;
    return zox_alive(e) ? e : 0;
}

// 4, 4-9, 10.3 or 10.0-7
static byte brain_read_range(const char* word, brain_range* range) {
    char* end;
    *range = (brain_range) { .from = -1, .to = -1 };
    range->first = range->last = word ? strtol(word, &end, 10) : 0;
    if (range->first <= 0) {
        return 0;
    }
    if (*end == '.') {
        const char* which = end + 1;
        range->from = range->to = strtol(which, &end, 10);
        if (end == which || range->from < 0) {
            return 0;
        }
    }
    if (*end == '-') {
        *(range->from < 0 ? &range->last : &range->to) = strtol(end + 1, &end, 10);
    }
    return !*end && range->last >= range->first && range->last < 1000000 && range->to >= range->from;
}

static byte brain_read_number(const char* word, float* value) {
    char* end;
    *value = word ? strtof(word, &end) : 0;
    return word && end != word && !*end;
}

// every neuron of a range there is, with which of a cluster's it is: [at] counts them, 0 past the last
static entity brain_range_at(ecs* world, const BrainNumbers* numbers, brain_range range, int at, int* index) {
    for (int i = range.first; i <= range.last; i++) {
        const entity e = brain_numbered(world, numbers, i);
        const int neurons = !e ? 0 : zox_has(e, Cluster) ? zox_get(e, ClusterEnds)->length : 1;
        const int from = int_max(0, range.from);
        const int count = int_min(neurons - 1, range.to < 0 ? neurons - 1 : range.to) - from + 1;
        if (at < count) {
            *index = from + at;
            return e;
        }
        at -= int_max(0, count);
    }
    return 0;
}

// a new number has to be free
static byte brain_number_new(ecs* world, BrainNumbers* numbers, int number, entity e) {
    while (numbers->length <= number) {
        add_to_BrainNumbers(numbers, 0);
    }
    numbers->value[number] = e;
    return 1;
}

static byte brain_do_neuron(ecs* world, entity brain, BrainNumbers* numbers, brain_range range, char** save) {
    enum { most = 12 };
    char* words[most];
    int count = 0;
    for (char* word = strtok_r(NULL, " ", save); word; word = strtok_r(NULL, " ", save)) {
        if (count == most) {
            return 0;
        }
        words[count++] = word;
    }
    float bias = 0, hold = 0, threshold = 0, rate = 0, sense = 0, attention = 0, thinks = 0;
    int kind = -1;
    byte has[7] = { 0 };
    static const char* names[] = { "bias", "hold", "threshold", "rate", "sense", "attention", "thinks" };
    float* values[] = { &bias, &hold, &threshold, &rate, &sense, &attention, &thinks };
    for (int i = 0; i < count; i++) {
        byte known = 0;
        for (int j = 0; j < 3; j++) {
            if (!strcmp(words[i], neural_kind_names[j])) {
                kind = j;
                known = 1;
            }
        }
        for (int j = 0; j < 7 && !known; j++) {
            if (!strcmp(words[i], names[j])) {
                known = has[j] = i + 1 < count && brain_read_number(words[i + 1], values[j]);
                i++;
                break;
            }
        }
        if (!known) {
            return 0;
        }
    }
    for (int number = range.first; number <= range.last; number++) {
        entity e = brain_numbered(world, numbers, number);
        if (range.from >= 0 && (!e || !zox_has(e, Cluster) || range.to >= zox_get(e, ClusterEnds)->length || has[3] || has[4])) {
            return 0;
        }
        if ((has[5] || has[6]) && (range.from >= 0 || !e || !zox_has(e, Cluster))) {
            return 0;
        }
        if (range.from >= 0) {
            for (int i = range.from; i <= range.to; i++) {
                const ClusterSettings* had = zox_get(e, ClusterSettings);
                neuron_settings settings = had ? had->value[i] : (neuron_settings) { 0 };
                settings.kind = kind >= 0 ? (neural_activation_kind) kind : settings.kind;
                settings.bias = has[0] ? bias : settings.bias;
                settings.hold = has[1] ? hold : settings.hold;
                settings.threshold = has[2] ? threshold : settings.threshold;
                cluster_set_neuron(world, e, i, settings);
            }
            continue;
        }
        if (!e) {
            e = spawn_neuron(world, prefab_neuron, brain);
            brain_number_new(world, numbers, number, e);
        }
        if (kind >= 0) {
            zox_setv(e, NeuronKind, kind);
        }
        if (has[0]) {
            zox_setv(e, NeuronBias, bias);
        }
        if (has[1]) {
            zox_setv(e, NeuronHold, hold);
        }
        if (has[2]) {
            zox_setv(e, NeuronThreshold, threshold);
        }
        if (has[3]) {
            zox_setv(e, NeuronRate, rate);
        }
        if (has[4]) {
            zox_setv(e, NeuronSense, sense);
        }
        if (has[5]) {
            zox_setv(e, ClusterAttention, attention);
        }
        if (has[6]) {
            neural_set_rate(world, e, thinks);
        }
    }
    return 1;
}

static byte brain_do_cluster(ecs* world, entity brain, BrainNumbers* numbers, brain_range range, char** save) {
    float neurons;
    float rate = 0, attention = 0, thinks = 0;
    const byte sized = brain_read_number(strtok_r(NULL, " ", save), &neurons);
    byte known = 1, rated = 0, attended = 0;
    for (char* word = strtok_r(NULL, " ", save); word && known; word = strtok_r(NULL, " ", save)) {
        rated |= !strcmp(word, "rate");
        attended |= !strcmp(word, "attention");
        known = !strcmp(word, "rate") ? brain_read_number(strtok_r(NULL, " ", save), &rate)
            : !strcmp(word, "thinks") ? brain_read_number(strtok_r(NULL, " ", save), &thinks)
            : !strcmp(word, "attention") && brain_read_number(strtok_r(NULL, " ", save), &attention);
    }
    if (!known || !sized || neurons < 1 || neurons > 65536 || range.from >= 0 || range.first != range.last ||
        brain_numbered(world, numbers, range.first))
    {
        return 0;
    }
    int* ends = zox_malloc((int) neurons * sizeof(int));
    memset(ends, 0, (int) neurons * sizeof(int));
    const entity e = spawn_cluster(world, prefab_cluster, brain);
    cluster_wire(world, e, ends, neurons, NULL, NULL, NULL, 0);
    zox_free(ends);
    if (rated) {
        zox_setv(e, NeuronRate, rate);
    }
    if (attended) {
        zox_setv(e, ClusterAttention, attention);
    }
    if (thinks) {
        neural_set_rate(world, e, thinks);
    }
    return brain_number_new(world, numbers, range.first, e);
}

// a weight, or ~ and the most of a random one
static byte brain_read_weight(ecs* world, entity brain, const char* word, float* weight, float* most) {
    *weight = *most = 0;
    return !word ? 0 : *word == '~' ? brain_read_number(word + 1, most) : brain_read_number(word, weight);
}

static float brain_weight(ecs* world, entity brain, float weight, float most) {
    uint seed = zox_getv(brain, Seed);
    const float value = most ? (seed_next(&seed) / 4294967296.0f * 2 - 1) * most : weight;
    zox_setm(brain, Seed, seed);
    return value;
}

static byte brain_do_link(ecs* world, entity brain, const BrainNumbers* numbers, brain_range to, byte cut, char** save) {
    brain_range from;
    float weight = 0, most = 0;
    int index, heard;
    if (!brain_read_range(strtok_r(NULL, " ", save), &from) || !brain_range_at(world, numbers, from, 0, &heard) ||
        !brain_range_at(world, numbers, to, 0, &index) ||
        (!cut && !brain_read_weight(world, brain, strtok_r(NULL, " ", save), &weight, &most)))
    {
        return 0;
    }
    entity e;
    for (int i = 0; (e = brain_range_at(world, numbers, to, i, &index)); i++) {
        entity source;
        for (int j = 0; (source = brain_range_at(world, numbers, from, j, &heard)); j++) {
            if (cut && zox_has(e, Cluster)) {
                cluster_cut(world, e, index, source, heard);
            } else if (cut) {
                neuron_cut(world, e, source, heard);
            } else if (zox_has(e, Cluster)) {
                cluster_hear(world, e, index, source, heard, brain_weight(world, brain, weight, most));
            } else {
                neuron_hear(world, e, source, heard, brain_weight(world, brain, weight, most));
            }
        }
    }
    return 1;
}

// 8 4 activity -0.5: what 4 says, by this much, turns 8's activity. A cluster's neurons all together
static byte brain_do_steer(ecs* world, const BrainNumbers* numbers, brain_range to, char** save) {
    brain_range from;
    float weight;
    int index, what = 0;
    const byte read = brain_read_range(strtok_r(NULL, " ", save), &from);
    const char* word = strtok_r(NULL, " ", save);
    while (word && what < neuron_steer_count && strcmp(word, neuron_steer_names[what])) {
        what++;
    }
    const entity source = read ? brain_range_at(world, numbers, from, 0, &index) : 0;
    if (!source || !word || what == neuron_steer_count || to.from >= 0 || !brain_read_number(strtok_r(NULL, " ", save), &weight)) {
        return 0;
    }
    byte done = 0;
    for (int i = to.first; i <= to.last; i++) {
        const entity e = brain_numbered(world, numbers, i);
        if (e) {
            neuron_steer_by(world, e, source, index, what, weight);
            done = 1;
        }
    }
    return done;
}

static byte brain_do_settings(ecs* world, entity brain, char** save) {
    for (char* word = strtok_r(NULL, " ", save); word; word = strtok_r(NULL, " ", save)) {
        float value;
        if (!brain_read_number(strtok_r(NULL, " ", save), &value)) {
            return 0;
        }
        if (!strcmp(word, "rate")) {
            zox_setv(brain, NeuronRate, value);
        } else if (!strcmp(word, "fade")) {
            zox_setm(brain, TraceFade, value);
        } else if (!strcmp(word, "curious")) {
            zox_setm(brain, BrainCurious, value);
        } else if (!strcmp(word, "pace")) {
            zox_setm(brain, Rate, fmaxf(0.0001f, value));
        } else if (!strcmp(word, "thinks")) {
            neural_set_rate(world, brain, value);
        } else if (!strcmp(word, "attention")) {
            zox_setv(brain, BrainAttention, value);
        } else if (!strcmp(word, "room")) {
            zox_setv(brain, BrainRoom, value);
        } else if (!strcmp(word, "wait")) {
            zox_setm(brain, GrowthWait, value);
        } else if (!strcmp(word, "seed")) {
            zox_setm(brain, Seed, value);
        } else {
            return 0;
        }
    }
    return 1;
}

// what's to say next: said until the next frame, when it says its own again
static byte brain_do_say(ecs* world, const BrainNumbers* numbers, brain_range range, char** save) {
    float value;
    int index;
    if (!brain_read_number(strtok_r(NULL, " ", save), &value) || !brain_range_at(world, numbers, range, 0, &index)) {
        return 0;
    }
    entity e;
    for (int i = 0; (e = brain_range_at(world, numbers, range, i, &index)); i++) {
        for (int side = 0; side < 2; side++) {
            if (zox_has(e, Cluster)) {
                ClusterSignals* signals = zox_getm(e, ClusterSignals);
                signals->value[side * (signals->length / 2) + index] = value;
            } else {
                zox_getm(e, NeuronSignal)->value[side] = value;
            }
        }
    }
    return 1;
}

byte brain_do_line(ecs* world, entity brain, BrainNumbers* numbers, char* line) {
    line[strcspn(line, "#\r\n")] = 0;
    char* save;
    const char* what = strtok_r(line, " ", &save);
    brain_range range;
    float value;
    if (!what) {
        return 1;
    }
    if (!strcmp(what, "brain")) {
        return brain_do_settings(world, brain, &save);
    }
    if (!strcmp(what, "pause") || !strcmp(what, "go")) {
        zox_remove(brain, BrainSteps);
        brain_hold(world, brain, *what == 'p');
        return 1;
    }
    if (!strcmp(what, "step")) {
        const char* word = strtok_r(NULL, " ", &save);
        value = 1;
        if ((word && !brain_read_number(word, &value)) || value < 1) {
            return 0;
        }
        brain_step(world, brain, value);
        return 1;
    }
    if (!strcmp(what, "reward")) {
        if (!brain_read_number(strtok_r(NULL, " ", &save), &value)) {
            return 0;
        }
        zox_setm(brain, BrainReward, zox_getv(brain, BrainReward) + value);
        return 1;
    }
    if (!brain_read_range(strtok_r(NULL, " ", &save), &range)) {
        return 0;
    }
    if (!strcmp(what, "neuron")) {
        return brain_do_neuron(world, brain, numbers, range, &save);
    }
    if (!strcmp(what, "cluster")) {
        return brain_do_cluster(world, brain, numbers, range, &save);
    }
    if (!strcmp(what, "hear") || !strcmp(what, "cut")) {
        return brain_do_link(world, brain, numbers, range, *what == 'c', &save);
    }
    if (!strcmp(what, "steer")) {
        return brain_do_steer(world, numbers, range, &save);
    }
    if (!strcmp(what, "say")) {
        return brain_do_say(world, numbers, range, &save);
    }
    int index;
    entity e = brain_range_at(world, numbers, range, 0, &index);
    if (!e) {
        return 0;
    }
    if (!strcmp(what, "act")) {
        const char* word = strtok_r(NULL, " ", &save);
        value = 1;
        if (word && !brain_read_number(word, &value)) {
            return 0;
        }
        for (int i = 0; (e = brain_range_at(world, numbers, range, i, &index)); i++) {
            neuron_hear(world, brain, e, index, value);
        }
        return 1;
    }
    if (!strcmp(what, "remove") && range.from < 0) {
        for (int i = range.first; i <= range.last; i++) {
            if ((e = brain_numbered(world, numbers, i))) {
                neuron_remove(world, e);
            }
        }
        return 1;
    }
    return 0;
}
