entity spawn_realm(
    ecs* world,
    entity game,
    lint seed)
{
    zox_instance(prefab_realm);
    // named by its seed, the same each session: its definitions' paths (realm_42.Health) are saved (saves)
    char name[32];
    snprintf(name, sizeof(name), "realm_%lld", (long long) seed);
    zox_set_persistent_name(world, e, name);
    zox_setv(e, Seed, seed);
    zox_setv(e, WorldHeight, world_height_default);
#ifdef zox_tests
    // a test on a random world that fails runs again on it: zox_tst_seed=<seed> bash bsh/tst.sh <name>
    zox_log("[tst] world seed [%lld]", (long long) seed);
#endif
    set_noise_seed(seed);
    zox_link(world, game, RealmLink, e);
    zox_link_game(world, e, game);
    local_realm = e;
    return e;
}

// a realm with a new seed, onto a game
void spawn_new_realm(ecs* world, entity game) {
    lint seed = get_unique_time_seed();
    // the same land every run, i.e. to compare perf tests (zox_tst_seed=666 bash bsh/tst.sh perf_fly)
    const char* tst_seed = getenv("zox_tst_seed");
    if (tst_seed) {
        seed = strtoll(tst_seed, NULL, 10);
    }
    spawn_realm(world, game, seed);
}
