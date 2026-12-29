// Genomes own their packed bytes independently of any live brain.
entity spawn_genome(ecs* world, const byte* bytes, int length) {
    if (!bytes || length <= 0) {
        return 0;
    }
    entity e = zox_new();
    zox_add(e, Genome);
    Genome* genome = zox_getm(e, Genome);
    resize_Genome(genome, length);
    if (genome->length != length) {
        zox_delete(e);
        return 0;
    }
    memcpy(genome->value, bytes, length);
    return e;
}
