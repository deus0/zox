// links of a cluster's put in, changed or cut while it runs, the rest keep their weights, traces and signals
//  - its wiring is its own from then on, the ones made alike keep theirs
//  - it goes through all its links each time: for many, cluster_wire sets them all at once
//  - one change a cluster a frame from a system, as neuron_hear

// how its links will be, each with where it was
typedef struct {
    int neurons, links, outside_count;
    int* ends;
    uint* hears;
    float* weights;
    int* links_from;
    cluster_source* outside;
    int* heard_from;            // its neurons then those from outside
} cluster_edit;

static cluster_edit cluster_edit_begin(const ClusterEnds* ends, const ClusterHears* hears, const ClusterOutside* outside) {
    cluster_edit edit = { .neurons = ends->length };
    const int links = hears->length + 1;
    const int heard = ends->length + outside->length + 1;
    edit.ends = zox_malloc(ends->length * sizeof(int));
    edit.hears = zox_malloc(links * sizeof(uint));
    edit.weights = zox_malloc(links * sizeof(float));
    edit.links_from = zox_malloc(links * sizeof(int));
    edit.outside = zox_malloc((outside->length + 1) * sizeof(cluster_source));
    edit.heard_from = zox_malloc(heard * sizeof(int));
    for (int i = 0; i < heard; i++) {
        edit.heard_from[i] = i;
    }
    return edit;
}

static void cluster_edit_link(cluster_edit* edit, uint heard, float weight, int from) {
    edit->hears[edit->links] = heard;
    edit->weights[edit->links] = weight;
    edit->links_from[edit->links++] = from;
}

static void cluster_edit_end(ecs* world, entity e, cluster_edit* edit) {
    ClusterSignals had = { 0 };
    ClusterSignals signals = { 0 };
    const byte learns = zox_has(e, NeuronOwed);
    NeuronTraces traces = { 0 };
    NeuronOwed owed = { 0 };
    clone_ClusterSignals(&had, zox_get(e, ClusterSignals));
    if (learns) {
        clone_NeuronTraces(&traces, zox_get(e, NeuronTraces));
        clone_NeuronOwed(&owed, zox_get(e, NeuronOwed));
    }
    const int heard = edit->neurons + edit->outside_count;
    initialize_ClusterSignals(&signals, 2 * heard);
    for (int side = 0; side < 2; side++) {
        for (int i = 0; i < heard; i++) {
            signals.value[side * heard + i] = i < edit->neurons ? had.value[side * (had.length / 2) + i] : 0;
        }
    }
    cluster_wire(world, e, edit->ends, edit->neurons, edit->hears, edit->weights, edit->outside, edit->outside_count);
    zox_set_ptr(e, ClusterSignals, signals);
    if (learns) {
        neuron_keep_credit(world, e, &traces, edit->links, edit->links_from, &owed, heard, edit->heard_from);
    }
    dispose_ClusterSignals(&had);
    dispose_ClusterSignals(&signals);
    dispose_NeuronTraces(&traces);
    dispose_NeuronOwed(&owed);
    zox_free(edit->ends);
    zox_free(edit->hears);
    zox_free(edit->weights);
    zox_free(edit->links_from);
    zox_free(edit->outside);
    zox_free(edit->heard_from);
}

// [neuron] of the cluster hears [source] from the next frame, one of its own if that's the cluster itself, or at another weight if it
//  does already
void cluster_hear(ecs* world, entity e, int neuron, entity source, int index, float weight) {
    const ClusterEnds* ends = zox_get(e, ClusterEnds);
    const ClusterHears* hears = zox_get(e, ClusterHears);
    const ClusterOutside* outside = zox_get(e, ClusterOutside);
    int at = 0;
    while (at < outside->length && (outside->value[at].source != source || outside->value[at].index != index)) {
        at++;
    }
    const uint heard = source == e ? index : ends->length + at;
    for (int i = neuron ? ends->value[neuron - 1] : 0; i < ends->value[neuron]; i++) {
        if (hears->value[i] == heard) {
            ClusterWeights* weights = zox_getm(e, ClusterWeights);
            own_ClusterWeights(weights);
            weights->value[i] = weight;
            return;
        }
    }
    const float* weights = zox_get(e, ClusterWeights)->value;
    cluster_edit edit = cluster_edit_begin(ends, hears, outside);
    for (int i = 0, link = 0; i < ends->length; i++) {
        for (; link < ends->value[i]; link++) {
            cluster_edit_link(&edit, hears->value[link], weights[link], link);
        }
        if (i == neuron) {
            cluster_edit_link(&edit, heard, weight, -1);
        }
        edit.ends[i] = edit.links;
    }
    for (int i = 0; i < outside->length; i++) {
        edit.outside[i] = outside->value[i];
    }
    edit.outside[outside->length] = (cluster_source) { source, index };
    edit.outside_count = outside->length + (source != e && at == outside->length);
    cluster_edit_end(world, e, &edit);
}

// [neuron] of the cluster doesn't hear [source] from the next frame, -1 none of it does, [index] -1 none of a cluster's
//  - one from outside that none of it hears any more is let go
void cluster_cut(ecs* world, entity e, int neuron, entity source, int index) {
    const ClusterEnds* ends = zox_get(e, ClusterEnds);
    const ClusterHears* hears = zox_get(e, ClusterHears);
    const ClusterOutside* outside = zox_get(e, ClusterOutside);
    int at = 0;
    while (source != e && at < outside->length && outside->value[at].source != source) {
        at++;
    }
    if (source != e && at == outside->length) {
        return;
    }
    const float* weights = zox_get(e, ClusterWeights)->value;
    cluster_edit edit = cluster_edit_begin(ends, hears, outside);
    int* now = zox_malloc((outside->length + 1) * sizeof(int));       // where each from outside is now, -1 let go
    memset(now, -1, (outside->length + 1) * sizeof(int));
    for (int i = 0, link = 0; i < ends->length; i++) {
        for (; link < ends->value[i]; link++) {
            const int from = (int) hears->value[link] - ends->length;
            const cluster_source heard = from < 0 ? (cluster_source) { e, from + ends->length } : outside->value[from];
            if ((neuron >= 0 && neuron != i) || heard.source != source || (index >= 0 && heard.index != index)) {
                cluster_edit_link(&edit, hears->value[link], weights[link], link);
                if (from >= 0) {
                    now[from] = 0;
                }
            }
        }
        edit.ends[i] = edit.links;
    }
    for (int i = 0; i < outside->length; i++) {
        if (now[i] < 0) {
            neuron_find_listeners(world, outside->value[i].source);
            continue;
        }
        now[i] = edit.outside_count;
        edit.heard_from[ends->length + edit.outside_count] = ends->length + i;
        edit.outside[edit.outside_count++] = outside->value[i];
    }
    for (int i = 0; i < edit.links; i++) {
        const int from = (int) edit.hears[i] - ends->length;
        edit.hears[i] = from < 0 ? edit.hears[i] : (uint) (ends->length + now[from]);
    }
    zox_free(now);
    cluster_edit_end(world, e, &edit);
}

// one of its neurons' settings, the others keep theirs
void cluster_set_neuron(ecs* world, entity e, int neuron, neuron_settings settings) {
    const ClusterSettings* had = zox_get(e, ClusterSettings);
    ClusterSettings all = { 0 };
    initialize_ClusterSettings(&all, zox_get(e, ClusterEnds)->length);
    if (had) {
        memcpy(all.value, had->value, all.length * sizeof(neuron_settings));
    } else {
        memset(all.value, 0, all.length * sizeof(neuron_settings));
    }
    all.value[neuron] = settings;
    zox_set_ptr(e, ClusterSettings, all);
    dispose_ClusterSettings(&all);
}

// a small neuron or a cluster out of its brain, and the links to it. Deleted without this it's only silent, its links stay
//  - by the links as they are now, not its NeuronListeners, which are a frame behind
void neuron_remove(ecs* world, entity e) {
    const entity brain = zox_get_parent(world, e);
    const ordered_children all = zox_get_ordered_children(world, brain);
    neuron_cut(world, brain, e, -1);
    for (int i = 0; i < all.length; i++) {
        const entity other = all.value[i];
        neuron_steer_cut(world, other, e);
        if (other != e && zox_has(other, Cluster)) {
            cluster_cut(world, other, -1, e, -1);
        } else if (other != e) {
            neuron_cut(world, other, e, -1);
        }
    }
    zox_delete(e);
}
