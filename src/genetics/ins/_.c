// a genome is an entity of its own, its bytes no brain's or body's
entity spawn_genome(ecs* world, const byte* bytes, int length) {
    if (!bytes || length <= 0) {
        return 0;
    }
    entity e = zox_new();
    zox_add(e, Genome);
    genome_write(world, e, bytes, length);
    return e;
}

// one's genes from now on, whatever its seed says: had from parents, chosen, or its own changed
//  - saved with it and told to a room, there too its body is made again by them (eve/_.c, parts)
entity genome_give(ecs* world, entity character, const byte* bytes, int length) {
    entity e = genome_of(world, character);
    if (!e) {
        e = zox_new();
        zox_set_parent_non_fragment(world, e, character);
    } else if (genome_is_of_seed(world, e)) {
        zox_remove(e, ShareApart);
    }
    genome_write(world, e, bytes, length);
    save_identify_child(world, e, character);
    return e;
}
