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

// once a link to it comes or goes: who in its brain hears it, the brain itself too
void neuron_listeners_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(NeuronListeners);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(NeuronListeners, listeners);
        dispose_NeuronListeners(listeners);
        const entity brain = zox_get_parent(world, e);
        const ordered_children all = zox_get_ordered_children(world, brain);
        neuron_find_in_links(world, e, brain, listeners);
        for (int j = 0; j < all.length; j++) {
            neuron_find_in_links(world, e, all.value[j], listeners);
        }
        zox_remove(e, FindListeners);
    }
    zox_sys_on_end();
} zoxd_system(neuron_listeners_system);
