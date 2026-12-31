#include "born.c"

static byte genetics_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tsts_genetics(void) {
    zox_tst_add("genome_seed", genetics_ready, genome_seed_check, 10);
    zox_tst_set_manual("genome_seed");
    zox_tst_add("genome_born", genetics_ready, genome_born_check, 10);
    zox_tst_set_manual("genome_born");
    zox_tst_add("genome_given", genetics_ready, genome_given_check, 10);
    zox_tst_set_manual("genome_given");
}
