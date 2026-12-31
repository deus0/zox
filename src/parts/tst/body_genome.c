// tst: body_genome, a body is made again as its genes change (eve/genome.c)
//  - one with a body asks for it, one that has none yet doesn't
//  - run: bash bsh/tst.sh body_genome
static void body_genome_check(ecs* world) {
    const byte bytes[] = { 1, 2 };
    for (byte had = 0; had < 2; had++) {
        const entity e = zox_new();
        zox_setv(e, BodyDirty, zox_dirty_none);
        if (had) {
            zox_add(e, SkeletonOwner);
        }
        genome_give(world, e, bytes, 2);
        zox_tst_check(zox_has(e, BodyAgain) == had, "with a body [%i] it's asked again [%i]", had, zox_has(e, BodyAgain));
        zox_delete(e);
    }
}
