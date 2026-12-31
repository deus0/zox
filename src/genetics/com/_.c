zoxc_bytes(Genome);     // one's own genes, a byte each: 0 a gene's least, 255 its most. On an entity of its own, under whose they are (ins/_.c)
zox_tag(GenomeLink);

// one gene of a kind: how much of one thing. What it changes is a float in a component, so what reads that knows nothing of genes
typedef struct {
    const char* name;       // by it one's drawn from a seed: never changed, or everyone is
    float least, most;      // what a byte of 0 and of 255 are, the same in every kind that can breed
    float from, to;         // the part of that its kind is born with
    entity component;
    uint offset;            // where in it
} Gene;
zoxc_arrayd(Genes, Gene);       // a kind's list, its characters' by inheritance. A Genome has the bytes alone: what each is, is its kind's to say

void zox_components_genetics(ecs* world) {
    zoxd_bytes(Genome);
    zoxd_nf_link(GenomeLink);
    zoxd_arrayd(Genes);
    zoxd_inherited(Genes);
    // a genome that was given (the rest are ShareApart, with no ID)
    zox_add(zox_id(Genome), Saved);
    zox_add(zox_id(Genome), Shared);
}
