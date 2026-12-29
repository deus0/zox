// tst: file_whole, a file saved again is written whole or not at all (saves/io/fun/whole.c)
//  - a realm's info saved, then saved again as nothing more can be written (a full disk): it says so, and loads as it was first saved
//  - nothing of the try is left beside it, and the next save that can be written is
//  - linux: a limit of 0 bytes a file stands in for the full disk
//  - run: bash bsh/tst.sh file_whole
#ifdef zox_linux
#include <sys/resource.h>

static void zox_tst_file_whole_check(ecs* world) {
    (void) world;
    char folder[512], beside[600];
    snprintf(folder, sizeof(folder), "%s", zox_tst_path("realm"));
    zox_mkdir(folder);
    snprintf(beside, sizeof(beside), "%s/realm.txt" zox_file_new, folder);
    RealmInfo info = { .seed = 11, .name = "Old Lands", .time = 825 };
    zox_tst_check(save_realm_info(folder, &info), "it couldn't be saved at first");
    struct rlimit before;
    getrlimit(RLIMIT_FSIZE, &before);
    const struct rlimit full = { 0, before.rlim_max };
    void (*handler)(int) = signal(SIGXFSZ, SIG_IGN);
    setrlimit(RLIMIT_FSIZE, &full);
    info.time = 900;
    const byte saved = save_realm_info(folder, &info);
    setrlimit(RLIMIT_FSIZE, &before);
    signal(SIGXFSZ, handler);
    zox_tst_check(!saved, "with nothing more to be written it says it saved");
    RealmInfo loaded;
    zox_tst_check(load_realm_info(folder, &loaded) && loaded.seed == 11 && loaded.time == 825 && !strcmp(loaded.name, "Old Lands"),
        "its last save is gone: seed [%u] name [%s] time [%.1f]", loaded.seed, loaded.name, loaded.time);
    zox_tst_check(access(beside, F_OK) != 0, "what couldn't be written is left beside it");
    zox_tst_check(save_realm_info(folder, &info) && load_realm_info(folder, &loaded) && loaded.time == 900, "it couldn't be saved after");
}
#endif
