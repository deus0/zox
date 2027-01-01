/*
 * +------------------------------------------------------------------+
 * | Zox Module: Musics                                               |
 * |                                                                  |
 * |  Notes - Songs - Jingles - Playlists                             |
 * |                                                                  |
 * |  Uses: Sounds                                                    |
 * |                                                                  |
 * +------------------------------------------------------------------+
 */
// TODO: make sub modules:
//      - notes
//      - songs
//      - playlists
//      - io

#include "set/_.c"
#include "com/_.c"
#include "dat/_.c"
#include "cnv/_.c"
#include "playlists/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

#ifdef zox_tests
// the test level (games/tst/level.c): silent, a realm's instruments took a second to make
static void zox_tst_level_musics() {
    zox_disable_instruments = 1;
}
#endif

void import_musics(ecs* world) {
    zox_module(musics);
    zox_launch_help("Audio",
        "        --nomusic           no music\n");
    zox_components_musics(world);
    zox_systems_music(world);
    spawn_launch_arg(world, zox_lookup(world, "musics"), "--nomusic");
    zox_events_musics(world);
    spawn_prefabs_musics(world);
    zox_add_module(playlists);
#ifdef zox_tests
    zox_tsts_musics(world);
    zox_tst_add_level(zox_tst_level_musics);
#endif
}
