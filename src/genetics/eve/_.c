// one born, its seed set: its genome made from it, before any system sees it, so no system's order matters
//  - one that was given its genes (loaded, a room's, a child) keeps them
void genome_born_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Seed);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Seed, seed);
        entity genome = genome_of(world, e);
        if (genome && !genome_is_of_seed(world, genome)) {
            continue;
        }
        if (!genome) {
            genome = zox_new();
            zox_add(genome, ShareApart);
            zox_set_parent_non_fragment(world, genome, e);
        }
        const Genes* genes = zox_get(e, Genes);
        byte* bytes = malloc(genes->length + 1);
        for (int j = 0; bytes && j < genes->length; j++) {
            bytes[j] = gene_from_seed(&genes->value[j], seed->value);
        }
        if (bytes) {
            genome_write(world, genome, bytes, genes->length);
        }
        free(bytes);
    }
}

// one has one genome, the last set: a seed's is never set over a given one (genome_born_event)
static void genome_others_go(ecs* world, entity character, entity genome) {
    zox_each_child(world, character, zox_id(Genome), other) {
        if (other != genome) {
            zox_delete(other);
        }
    }
}

// a genome's bytes set, by a seed, a save, a room or a change: what they change of whose it is, with them
void genome_set_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Genome);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Genome, genome);
        const entity character = zox_get_parent(world, e);
        if (zox_valid(character) && zox_has(character, Genes)) {
            genome_others_go(world, character, e);
            genome_set(world, character, zox_get(character, Genes), genome);
        }
    }
}

void zox_events_genetics(ecs* world) {
    zox_observer(genome_born_event, EcsOnSet, [in] core.Seed, [none] genetics.Genes);
    zox_observer(genome_set_event, EcsOnSet, [in] genetics.Genome);
}
