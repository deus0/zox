// a brain born of a genome. Format 1: a weight a sense, offset binary, for one output that says yes or no
//  - its senses are its first neurons, in the genome's order. It learns once it has a NeuronRate, its genome stays as it was
entity spawn_genome_brain(ecs* world, entity genome_entity) {
    const Genome* genome = zox_valid(genome_entity) ? zox_get(genome_entity, Genome) : NULL;
    if (!genome || genome->length < 2 || genome->value[0] != 1) {
        return 0;
    }
    const entity brain = spawn_brain(world, prefab_brain);
    zox_link(world, brain, GenomeLink, genome_entity);
    NeuronLinks links = { 0 };
    for (int i = 1; i < genome->length; i++) {
        const entity sense = spawn_neuron(world, prefab_neuron, brain);
        zox_setv(sense, NeuronSense, 0);
        add_to_NeuronLinks(&links, (neuron_link) { sense, 0, ((int) genome->value[i] - 128) / 32.0f });
    }
    const entity output = spawn_neuron(world, prefab_neuron, brain);
    zox_set_ptr(output, NeuronLinks, links);
    dispose_NeuronLinks(&links);
    neuron_hear(world, brain, output, 0, 1);
    return brain;
}
