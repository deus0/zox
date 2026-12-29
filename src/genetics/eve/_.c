// one born, its seed set: its genes and all they change with it, before any system sees it, so no system's order matters
void genome_born_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Seed);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Seed, seed);
        const Genes* genes = zox_get(e, Genes);
        Genome genome = { 0 };
        initialize_Genome(&genome, genes->length);
        for (int j = 0; j < genome.length; j++) {
            genome.value[j] = gene_from_seed(&genes->value[j], seed->value);
        }
        genome_set(world, e, genes, &genome);
        zox_set_ptr(e, Genome, genome);
        dispose_Genome(&genome);
    }
}

void zox_events_genetics(ecs* world) {
    zox_observer(genome_born_event, EcsOnSet, [in] core.Seed, [none] genetics.Genes);
}
