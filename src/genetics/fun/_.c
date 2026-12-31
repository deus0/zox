// from a seed to genes, and from genes to what they change
//  - tst: genome_seed, genome_set

// a value of a gene as its byte
static inline byte gene_byte(const Gene* gene, float value) {
    const float wide = gene->most - gene->least;
    return wide > 0 ? (byte) int_clamp((int) lroundf(255 * (value - gene->least) / wide), 0, 255) : 0;
}

static inline float gene_value(const Gene* gene, byte value) {
    return gene->least + (gene->most - gene->least) * value / 255.0f;
}

// one's first, from its seed and its gene's name: the same on any machine, and a gene added or moved changes no other
static inline byte gene_from_seed(const Gene* gene, lint seed) {
    const int low = gene_byte(gene, gene->from), high = gene_byte(gene, gene->to);
    return (byte) seed_range((uint) seed_of(seed, gene->name, 0), low, int_max(low, high) + 1);
}

// a kind's part of a gene, narrower than its list's (or one value)
void gene_narrow(Genes* genes, const char* name, float from, float to) {
    for (int i = 0; i < genes->length; i++) {
        if (!strcmp(genes->value[i].name, name)) {
            genes->value[i].from = from;
            genes->value[i].to = to;
            return;
        }
    }
    zox_loge("no gene [%s] to narrow", name);
}

// one's genome, an entity under it, 0 none. A brain has its by a link (GenomeLink)
entity genome_of(ecs* world, entity character) {
    return zox_get_child_by_id(world, character, zox_id(Genome));
}

// it had it from its seed, which it comes back from: not saved, nor told to a room. Any other was given it
static inline byte genome_is_of_seed(ecs* world, entity genome) {
    return zox_has(genome, ShareApart);
}

// what one's genes change, each component written once, whole: what no gene is of in it is 0. A gene its kind got since the genome was made
//  is its seed's
void genome_set(ecs* world, entity e, const Genes* genes, const Genome* genome) {
    const lint seed = zox_has(e, Seed) ? zox_getv(e, Seed) : 0;
    for (int i = 0; i < genes->length; i++) {
        const entity component = genes->value[i].component;
        const uint size = zox_id_size(component);
        byte value[64] __attribute__((aligned)) = { 0 }, first = 1;
        for (int j = 0; j < i; j++) {
            first &= genes->value[j].component != component;
        }
        if (!first) {
            continue;
        }
        for (int j = i; j < genes->length; j++) {
            const Gene* gene = &genes->value[j];
            if (gene->component != component) {
                continue;
            }
            if (size > sizeof(value) || gene->offset + sizeof(float) > size) {
                zox_loge("gene [%s] is of no float in its component", gene->name);
                return;
            }
            const float its = gene_value(gene, j < genome->length ? genome->value[j] : gene_from_seed(gene, seed));
            memcpy(value + gene->offset, &its, sizeof(its));
        }
        zox_set_id_bytes(e, component, size, value);
    }
}

static void genome_write(ecs* world, entity genome, const byte* bytes, int length) {
    Genome value = { 0 };
    initialize_Genome(&value, length);
    memcpy(value.value, bytes, length);
    zox_set_ptr(genome, Genome, value);
    dispose_Genome(&value);
}

// one's genes in words, each after a space: "height 1.62". Nothing without them
void genome_text(const Genes* genes, const Genome* genome, char* text, size_t size) {
    size_t at = 0;
    text[0] = 0;
    for (int i = 0; genes && genome && i < genes->length && i < genome->length && at < size; i++) {
        at += snprintf(text + at, size - at, "%s %s %.2f", i ? "," : "", genes->value[i].name, gene_value(&genes->value[i], genome->value[i]));
    }
}
