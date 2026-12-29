static inline byte neuron_in_brain(ecs* world, entity e) {
    return zox_alive(e) && (zox_has(e, Neuron) || zox_has(e, Cluster));
}

static inline void neuron_find_listeners(ecs* world, entity source) {
    if (neuron_in_brain(world, source)) {
        zox_add(source, FindListeners);
    }
}

// its traces and what it owes, if its brain learns, for [links] and [heard] as they are now: each was at [from], -1 a new one
//  - [had] NULL: none yet of it
static void neuron_keep_credit(ecs* world, entity e, const NeuronTraces* had_traces, int links, const int* links_from,
    const NeuronOwed* had_owed, int heard, const int* heard_from)
{
    const int had = had_owed ? had_owed->length / 2 : 0;
    NeuronTraces traces = { 0 };
    NeuronOwed owed = { 0 };
    initialize_NeuronTraces(&traces, links);
    initialize_NeuronOwed(&owed, heard * 2);
    for (int i = 0; i < links; i++) {
        traces.value[i] = had_traces && links_from[i] >= 0 && links_from[i] < had_traces->length ? had_traces->value[links_from[i]] : 0;
    }
    for (int i = 0; i < heard; i++) {
        for (int side = 0; side < 2; side++) {
            owed.value[side * heard + i] = had && heard_from[i] >= 0 && heard_from[i] < had ? had_owed->value[side * had + heard_from[i]] : 0;
        }
    }
    zox_set_ptr(e, NeuronTraces, traces);
    zox_set_ptr(e, NeuronOwed, owed);
    dispose_NeuronTraces(&traces);
    dispose_NeuronOwed(&owed);
}

static inline byte neuron_link_is(neuron_link link, entity source, int index) {
    return link.source == source && (index < 0 || link.index == index);
}

// its links in place of what it has, each from where it was
static void neuron_set_links(ecs* world, entity e, NeuronLinks* links, int* from) {
    for (int i = 0; i < links->length; i++) {
        neuron_find_listeners(world, links->value[i].source);
    }
    if (zox_has(e, NeuronOwed)) {
        neuron_keep_credit(world, e, zox_get(e, NeuronTraces), links->length, from, zox_get(e, NeuronOwed), links->length, from);
    }
    zox_add(e, FindListeners);
    zox_set_ptr(e, NeuronLinks, *links);
    dispose_NeuronLinks(links);
    zox_free(from);
}

// [e] hears [source] from the next frame, or at another weight if it does already. A brain hears its outputs so
//  - its links are set as a whole, so a system on a worker can do it too, one change a neuron a frame then
void neuron_hear(ecs* world, entity e, entity source, int index, float weight) {
    const NeuronLinks* had = zox_get(e, NeuronLinks);
    NeuronLinks links = { 0 };
    clone_NeuronLinks(&links, had);
    int at = 0;
    while (at < links.length && !neuron_link_is(links.value[at], source, index)) {
        at++;
    }
    if (at == links.length) {
        add_to_NeuronLinks(&links, (neuron_link) { source, index, 0 });
    }
    links.value[at].weight = weight;
    int* from = zox_malloc(links.length * sizeof(int));
    for (int i = 0; i < links.length; i++) {
        from[i] = i;
    }
    neuron_set_links(world, e, &links, from);
}

// [e] doesn't hear [source] from the next frame, [index] -1 none of a cluster's
void neuron_cut(ecs* world, entity e, entity source, int index) {
    const NeuronLinks* had = zox_get(e, NeuronLinks);
    NeuronLinks links = { 0 };
    int* from = zox_malloc((had->length + 1) * sizeof(int));
    for (int i = 0; i < had->length; i++) {
        if (!neuron_link_is(had->value[i], source, index)) {
            from[links.length] = i;
            add_to_NeuronLinks(&links, had->value[i]);
        }
    }
    if (links.length < had->length) {
        neuron_find_listeners(world, source);
        neuron_set_links(world, e, &links, from);
    } else {
        dispose_NeuronLinks(&links);
        zox_free(from);
    }
}
