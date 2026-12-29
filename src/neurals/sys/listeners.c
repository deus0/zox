static void neuron_add_listener(NeuronListeners* listeners, entity listener, int link, int index) {
    add_to_NeuronListeners(listeners, (neuron_listener) { listener, link, index });
}

static void neuron_find_in_links(ecs* world, entity e, entity by, NeuronListeners* listeners) {
    const NeuronLinks* links = zox_get(by, NeuronLinks);
    for (int i = 0; links && i < links->length; i++) {
        if (links->value[i].source == e) {
            neuron_add_listener(listeners, by, i, links->value[i].index);
        }
    }
    const ClusterOutside* outside = zox_get(by, ClusterOutside);
    for (int i = 0; outside && i < outside->length; i++) {
        if (outside->value[i].source == e) {
            neuron_add_listener(listeners, by, zox_get(by, ClusterEnds)->length + i, outside->value[i].index);
        }
    }
}

static void neuron_find_listeners_of(ecs* world, entity e, entity brain, NeuronListeners* listeners) {
    const ordered_children all = zox_get_ordered_children(world, brain);
    neuron_find_in_links(world, e, brain, listeners);
    for (int i = 0; i < all.length; i++) {
        neuron_find_in_links(world, e, all.value[i], listeners);
    }
}

// in a brain that learns: who in it hears each that's new or heard by others now, the brain itself too, and its traces and what it owes
//  to go by its links. One that doesn't learn has none of it
void neuron_listeners_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NeuronLinks);
    zox_sys_in(ClusterEnds);
    zox_sys_in(ClusterHears);
    zox_sys_in(ClusterOutside);
    zox_sys_in(NeuronTraces);
    zox_sys_in(NeuronOwed);
    zox_sys_out(NeuronListeners);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const byte is_brain = zox_has(e, Brain);
        const entity brain = is_brain ? e : zox_get_parent(world, e);
        zox_remove(e, FindListeners);
        if (!zox_valid(brain) || !zox_has(brain, NeuronRate)) {
            continue;
        }
        if (!is_brain) {
            NeuronListeners listeners = { 0 };
            neuron_find_listeners_of(world, e, brain, &listeners);
            if (NeuronListeners_) {         // at once, so what's owed it this frame isn't missed
                dispose_NeuronListeners(&NeuronListeners_[i]);
                NeuronListeners_[i] = listeners;
            } else {
                zox_set_ptr(e, NeuronListeners, listeners);
                dispose_NeuronListeners(&listeners);
            }
        }
        const int links = NeuronLinks_ ? NeuronLinks_[i].length : ClusterHears_[i].length;
        const int heard = NeuronLinks_ ? links : ClusterEnds_[i].length + ClusterOutside_[i].length;
        if (!NeuronTraces_ || !NeuronOwed_ || NeuronTraces_[i].length != links || NeuronOwed_[i].length != heard * 2) {
            neuron_keep_credit(world, e, NULL, links, NULL, NULL, heard, NULL);
        }
    }
    zox_sys_on_end();
} zoxd_system(neuron_listeners_system);
