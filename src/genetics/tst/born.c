// tst: genome_seed, one's first genes are its seed's (fun/_.c), whatever else its kind's list has
//  - a seed gives the same genome twice; of 200 seeds in a row no two are alike
//  - every byte's in its kind's part of its gene, both ends of it come up; a part of one value gives that one
//  - a gene more, first in the list: the others' bytes are the same by their names
//  - run: bash bsh/tst.sh genome_seed
// tst: genome_born, one born has its genes and what they change as its seed is set (eve/_.c)
//  - a kind, and three of it made in one merge as a spawner's are, two of a seed: alike, the third not. The next to see them has
//    it all: no frame passes
//  - two genes in one component: both are written. A gene's value is its byte's, between its least and most
//  - run: bash bsh/tst.sh genome_born
// tst: genome_given, one given its genes keeps them, whatever its seed says (ins/_.c)
//  - given before its seed, after it, and twice: it has one genome, those bytes, and what they change. A gene its kind got since is its seed's
//  - saved and loaded again it has them, and once they changed too. One with its seed's has none in its file
//  - run: bash bsh/tst.sh genome_given
#define zox_tst_genes_count 4

static Genes zox_tst_genes(void) {
    const Gene list[zox_tst_genes_count] = {
        { "tall", 1, 2, 1, 2, zox_id(HeightFloat), 0 },
        { "wide", 0, 10, 2, 4, zox_id(Float3Value), offsetof(float3, x) },
        { "deep", 0, 10, 0, 10, zox_id(Float3Value), offsetof(float3, z) },
        { "still", 0, 1, 0.5f, 0.5f, zox_id(RadiusFloat), 0 }
    };
    Genes genes = { 0 };
    initialize_Genes(&genes, zox_tst_genes_count);
    memcpy(genes.value, list, sizeof(list));
    return genes;
}

static void genome_seed_check(ecs* world) {
    (void) world;
    Genes genes = zox_tst_genes();
    byte bytes[200][zox_tst_genes_count];
    byte low = 255, high = 0;
    for (int s = 0; s < 200; s++) {
        for (int i = 0; i < genes.length; i++) {
            const Gene* gene = &genes.value[i];
            bytes[s][i] = gene_from_seed(gene, s);
            const float value = gene_value(gene, bytes[s][i]), half = (gene->most - gene->least) / 510 + 0.0001f;
            zox_tst_check(value >= gene->from - half && value <= gene->to + half, "seed [%i]'s [%s] is [%f], not in [%f] to [%f]", s,
                gene->name, value, gene->from, gene->to);
            zox_tst_check(gene_from_seed(gene, s) == bytes[s][i], "seed [%i] gave two of [%s]", s, gene->name);
        }
        low = bytes[s][1] < low ? bytes[s][1] : low;
        high = bytes[s][1] > high ? bytes[s][1] : high;
        for (int other = 0; other < s; other++) {
            zox_tst_check(memcmp(bytes[s], bytes[other], zox_tst_genes_count), "seeds [%i] and [%i] are twins", other, s);
        }
    }
    zox_tst_check(low == gene_byte(&genes.value[1], 2) && high == gene_byte(&genes.value[1], 4), "a part from 2 to 4 came out [%i] to [%i]",
        low, high);
    Gene more[zox_tst_genes_count + 1] = { { "new", 0, 1, 0, 1, zox_id(RadiusFloat), 0 } };
    memcpy(more + 1, genes.value, zox_tst_genes_count * sizeof(Gene));
    for (int i = 0; i < zox_tst_genes_count; i++) {
        zox_tst_check(gene_from_seed(&more[i + 1], 7) == bytes[7][i], "a gene more changed [%s]", genes.value[i].name);
    }
    gene_narrow(&genes, "deep", 9, 10);
    zox_tst_check(gene_value(&genes.value[2], gene_from_seed(&genes.value[2], 7)) > 8.9f, "narrowed to 9 it isn't");
    dispose_Genes(&genes);
}

static void genome_born_check(ecs* world) {
    const entity kind = zox_new();
    Genes genes = zox_tst_genes();
    zox_set_ptr(kind, Genes, genes);
    entity born[3];
    zox_defer_begin();
    for (byte i = 0; i < 3; i++) {
        born[i] = zox_ins(world, kind);
        zox_setv(born[i], Seed, i == 2 ? 78 : 77);
    }
    zox_defer_end();
    const Genome* its[3];
    for (byte i = 0; i < 3; i++) {
        const entity genome = genome_of(world, born[i]);
        its[i] = genome ? zox_get(genome, Genome) : NULL;
        zox_tst_check(its[i] && its[i]->length == zox_tst_genes_count && zox_has(born[i], HeightFloat) && zox_has(born[i], Float3Value),
            "[%i] was born without its genes or what they change", i);
    }
    if (its[0] && its[1] && its[2] && zox_has(born[0], HeightFloat) && zox_has(born[0], Float3Value)) {
        zox_tst_check(!memcmp(its[0]->value, its[1]->value, zox_tst_genes_count), "two of one seed aren't alike");
        zox_tst_check(memcmp(its[0]->value, its[2]->value, zox_tst_genes_count), "two seeds are alike");
        const float3 size = zox_getv(born[0], Float3Value);
        zox_tst_check(zox_getv(born[0], HeightFloat) == gene_value(&genes.value[0], its[0]->value[0]) &&
            size.x == gene_value(&genes.value[1], its[0]->value[1]) && size.z == gene_value(&genes.value[2], its[0]->value[2]) && !size.y,
            "its genes say [%i %i %i], it's [%f] tall and [%f %f %f]", its[0]->value[0], its[0]->value[1], its[0]->value[2],
            zox_getv(born[0], HeightFloat), size.x, size.y, size.z);
        zox_tst_check(!genome_of(world, kind), "the kind has genes of its own");
    }
    dispose_Genes(&genes);
    for (byte i = 0; i < 3; i++) {
        zox_delete(born[i]);
    }
    zox_delete(kind);
}

static int zox_tst_genomes(ecs* world, entity e) {
    int count = 0;
    zox_each_child(world, e, zox_id(Genome), genome) {
        count += genome != 0;
    }
    return count;
}

// it has one genome of a byte over and over, one gene short, and its kind's last by its seed
static void zox_tst_genome_is(ecs* world, entity e, const Genes* genes, byte value, const char* when) {
    const entity genome = e ? genome_of(world, e) : 0;
    const Genome* its = genome ? zox_get(genome, Genome) : NULL;
    zox_tst_check(e && zox_tst_genomes(world, e) == 1 && its && its->length == zox_tst_genes_count - 1 && its->value[0] == value,
        "%s: [%i] genomes, not the one given", when, e ? zox_tst_genomes(world, e) : 0);
    zox_tst_check(e && zox_has(e, HeightFloat) && zox_getv(e, HeightFloat) == gene_value(&genes->value[0], value), "%s: it changes nothing", when);
    zox_tst_check(e && zox_has(e, RadiusFloat) && zox_getv(e, RadiusFloat) == gene_value(&genes->value[3], gene_from_seed(&genes->value[3], 77)),
        "%s: a gene got since isn't its seed's", when);
}

static void genome_given_check(ecs* world) {
    const entity kind = zox_new();
    zox_make_prefab(kind);
    zox_set_name(kind, "genome_given_kind");
    Genes genes = zox_tst_genes();
    zox_set_ptr(kind, Genes, genes);
    byte bytes[2][zox_tst_genes_count - 1];
    memset(bytes[0], 200, sizeof(bytes[0]));
    memset(bytes[1], 40, sizeof(bytes[1]));
    entity e[2];
    for (byte seed_first = 0; seed_first < 2; seed_first++) {
        const entity one = e[seed_first] = zox_ins(world, kind);
        zox_add(one, Saver);
        assign_entity_id(world, one);
        zox_defer_begin();
        if (seed_first) {
            zox_setv(one, Seed, 77);
        }
        genome_give(world, one, bytes[0], sizeof(bytes[0]));
        if (!seed_first) {
            zox_setv(one, Seed, 77);
        }
        zox_defer_end();
        zox_tst_genome_is(world, one, &genes, 200, seed_first ? "given after its seed" : "given before its seed");
    }
    const entity plain = zox_ins(world, kind);
    zox_add(plain, Saver);
    assign_entity_id(world, plain);
    zox_setv(plain, Seed, 77);
    zox_setv(plain, Seed, 78);
    zox_run(world, zox_id(save_identify_system));
    zox_tst_check(zox_tst_genomes(world, plain) == 1 && !zox_has(genome_of(world, plain), ID), "one with its seed's genes has a genome to save, or two");
    FILE* file = tmpfile();
    const ulong id = zox_getv(e[1], ID);
    zox_tst_check(file && save_tree_write(world, e[1], file), "it can't be saved");
    if (file) {
        genome_give(world, e[1], bytes[1], sizeof(bytes[1]));
        zox_tst_genome_is(world, e[1], &genes, 40, "given others");
        const entity changed = zox_id(Genome);
        zox_tst_check(save_tree_append_fields(world, file, genome_of(world, e[1]), &changed, 1), "a change of it can't be saved");
        const long whole = ftell(file);
        zox_delete(e[1]);
        rewind(file);
        e[1] = save_tree_read(world, file);
        zox_tst_check(whole > 0 && e[1] && zox_getv(e[1], ID) == id, "it can't be loaded");
        zox_tst_genome_is(world, e[1], &genes, 40, "loaded");
        fclose(file);
    }
    dispose_Genes(&genes);
    zox_delete(plain);
    zox_delete(e[0]);
    if (e[1]) {
        zox_delete(e[1]);
    }
    zox_delete(kind);
}
