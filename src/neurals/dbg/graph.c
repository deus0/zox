// a brain as a graph for graphviz (DOT): a neuron a node with what it says, a link an arrow with its weight, steering dotted
//  - a cluster is one node, its links from the same one outside one arrow with how many they are
//  - the stream is the caller's
static void brain_graph_links(ecs* world, entity e, int number, const BrainNumbers* numbers, FILE* stream) {
    const NeuronLinks* links = zox_get(e, NeuronLinks);
    for (int i = 0; links && i < links->length; i++) {
        if (zox_alive(links->value[i].source)) {
            fprintf(stream, "  n%i -> n%i [label=\"%g\"];\n", brain_number_of(numbers, links->value[i].source), number, links->value[i].weight);
        }
    }
    const ClusterOutside* outside = zox_get(e, ClusterOutside);
    const ClusterHears* hears = zox_get(e, ClusterHears);
    for (int i = 0; outside && i < outside->length; i++) {
        byte again = !zox_alive(outside->value[i].source);
        for (int j = 0; j < i; j++) {
            again |= outside->value[j].source == outside->value[i].source;
        }
        int count = 0;
        for (int j = 0; !again && j < hears->length; j++) {
            const int from = (int) hears->value[j] - zox_get(e, ClusterEnds)->length;
            count += from >= 0 && outside->value[from].source == outside->value[i].source;
        }
        if (count) {
            fprintf(stream, "  n%i -> n%i [label=\"%i links\"];\n", brain_number_of(numbers, outside->value[i].source), number, count);
        }
    }
    const NeuronSteers* steers = zox_get(e, NeuronSteers);
    for (int i = 0; steers && i < steers->length; i++) {
        if (zox_alive(steers->value[i].source)) {
            fprintf(stream, "  n%i -> n%i [label=\"%s %g\", style=dotted];\n", brain_number_of(numbers, steers->value[i].source), number,
                neuron_steer_names[steers->value[i].what], steers->value[i].weight);
        }
    }
}

void write_brain_graph(ecs* world, entity brain, const BrainNumbers* numbers, byte side, FILE* stream) {
    fprintf(stream, "digraph brain {\n  n0 [label=\"action %i\", shape=box];\n", zox_getv(brain, BrainAction));
    for (int i = 1; i < numbers->length; i++) {
        const entity e = numbers->value[i];
        if (zox_alive(e) && zox_has(e, Cluster)) {
            fprintf(stream, "  n%i [label=\"%i: %i neurons\", shape=box3d];\n", i, i, zox_get(e, ClusterEnds)->length);
        } else if (zox_alive(e)) {
            fprintf(stream, "  n%i [label=\"%i: %g\"];\n", i, i, neuron_signal_on(world, e, 0, side));
        }
    }
    for (int i = 0; i < numbers->length; i++) {
        if (zox_alive(numbers->value[i])) {
            brain_graph_links(world, numbers->value[i], i, numbers, stream);
        }
    }
    fprintf(stream, "}\n");
}
