// a field's number as text, and what giving it another is as a line of the brain's text
static const char* const brain_field_names[brain_field_count] = { "says", "sense", "bias", "hold", "threshold", "rate", "weight", "trace",
    "action", "usual reward", "last reward", "lost", "reward it", "line" };

static float brain_field_trace_now(ecs* world, entity e, brain_field field) {
    const NeuronLinks* links = zox_get(e, NeuronLinks);
    const NeuronTraces* traces = zox_get(e, NeuronTraces);
    for (int i = 0; links && traces && i < int_min(links->length, traces->length); i++) {
        if (links->value[i].source == field.source && links->value[i].index == field.index) {
            return traces->value[i];
        }
    }
    return 0;
}

static float brain_field_weight_now(ecs* world, entity e, brain_field field) {
    const NeuronLinks* links = zox_get(e, NeuronLinks);
    for (int i = 0; links && i < links->length; i++) {
        if (links->value[i].source == field.source && links->value[i].index == field.index) {
            return links->value[i].weight;
        }
    }
    return brain_wire_heard(world, e, field.source).weight;     // a cluster's heaviest
}

static float brain_field_value(ecs* world, entity e, brain_field field) {
    switch (field.kind) {
        case brain_field_says: return neuron_signal(world, e, 0);
        case brain_field_sense: return zox_has(e, NeuronSense) ? zox_getv(e, NeuronSense) : 0;
        case brain_field_bias: return zox_has(e, NeuronBias) ? zox_getv(e, NeuronBias) : 0;
        case brain_field_hold: return zox_has(e, NeuronHold) ? zox_getv(e, NeuronHold) : 0;
        case brain_field_threshold: return zox_has(e, NeuronThreshold) ? zox_getv(e, NeuronThreshold) : 0;
        case brain_field_rate: return zox_has(e, NeuronRate) ? zox_getv(e, NeuronRate) : 0;
        case brain_field_weight: return brain_field_weight_now(world, e, field);
        case brain_field_trace: return brain_field_trace_now(world, e, field);
        case brain_field_usual: return zox_getv(e, BrainUsual);
        case brain_field_rewarded: return zox_alive(field.source) ? zox_getv(field.source, BrainRewardSeen) : 0;
        default: return 0;
    }
}

// "" once what it's of is gone
void brain_field_text(ecs* world, entity e, brain_field field, char* text, uint size) {
    text[0] = 0;
    if (!zox_alive(e) || field.kind == brain_field_reward || field.kind == brain_field_line) {
        return;
    }
    if (field.kind == brain_field_action) {
        const BrainChances* chances = zox_get(e, BrainChances);
        const int action = zox_getv(e, BrainAction);
        if (action >= 0 && action < chances->length) {
            snprintf(text, size, "%i at %i%%", action, (int) roundf(chances->value[action] * 100));
        }
    } else if (field.kind == brain_field_lost) {
        const Pendulum* p = zox_get(e, Pendulum);
        if (p) {
            snprintf(text, size, "%i of %i", p->value.lost, p->value.pushed);
        }
    } else if (field.kind == brain_field_says && zox_has(e, Cluster)) {
        snprintf(text, size, "%s", zox_has(e, ClusterRests) ? "rests" : "runs");
    } else if (field.kind == brain_field_rate || field.kind == brain_field_trace) {
        snprintf(text, size, "%.3f", brain_field_value(world, e, field));
    } else {
        const float value = brain_field_value(world, e, field);
        snprintf(text, size, "%+.2f", fabsf(value) < 0.005f ? 0 : value);
    }
}

static void brain_view_name(ecs* world, entity e, int index, char* name, uint size) {
    snprintf(name, size, zox_has(e, Cluster) ? "%i.%i" : "%i", brain_view_number(world, e), index);
}

// 0 if it's nothing one can give
byte brain_field_line_of(ecs* world, entity e, brain_field field, const char* text, char* line, uint size) {
    const int number = brain_view_number(world, e);
    char source[24];
    if (!text[0]) {
        return 0;
    }
    switch (field.kind) {
        case brain_field_says:
            snprintf(line, size, "say %i %s", number, text);
            return 1;
        case brain_field_sense:
        case brain_field_bias:
        case brain_field_hold:
        case brain_field_threshold:
            snprintf(line, size, "neuron %i %s %s", number, brain_field_names[field.kind], text);
            return 1;
        case brain_field_rate:
            if (zox_has(e, Brain)) {
                snprintf(line, size, "brain rate %s", text);
            } else {
                snprintf(line, size, "neuron %i rate %s", number, text);
            }
            return 1;
        case brain_field_weight:
            if (!zox_alive(field.source) || zox_has(e, Cluster)) {
                return 0;
            }
            brain_view_name(world, field.source, field.index, source, sizeof(source));
            snprintf(line, size, "hear %i %s %s", number, source, text);
            return 1;
        case brain_field_reward:
            snprintf(line, size, "reward %s", text);
            return 1;
        case brain_field_line:
            snprintf(line, size, "%s", text);
            return 1;
        default:
            return 0;
    }
}
