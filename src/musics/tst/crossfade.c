// tst: music_crossfade, the main menu plays its theme, it crossfades with the game's music
//  - a holder (the game's place) and a realm's music, bare entities with no game: the menu music is the menu theme, its notes
//      composed, playing as it fades in
//  - playing the realm's music crossfades to it: the menu music fades out and stops, the realm's fades in full
//  - playing the menu music again crossfades back, the theme composed anew (a new seed, its notes again)
//  - run: bash bsh/tst.sh music_crossfade
static entity zox_tst_crossfade_holder, zox_tst_crossfade_menu, zox_tst_crossfade_realm;
static int zox_tst_crossfade_stage;
static lint zox_tst_crossfade_seed;
static uint zox_tst_crossfade_tune;

// its notes as one number, the same only if they are
static uint zox_tst_crossfade_notes(ecs* world, entity music) {
    const ordered_children notes = zox_get_ordered_children(world, music);
    uint tune = 0;
    for (int i = 0; i < notes.length; i++) {
        tune = tune * 31 + (uint) zox_getv(notes.value[i], SoundFrequencyIndex) + 1;
    }
    return tune;
}

// the music is on, and has faded all the way in
static inline byte zox_tst_crossfade_full(ecs* world, entity music) {
    return zox_valid(music) && zox_getv(music, MusicEnabled) && zox_getv(music, MusicVolume) >= 1;
}

// the music has faded out and stopped
static inline byte zox_tst_crossfade_stopped(ecs* world, entity music) {
    return zox_valid(music) && !zox_getv(music, MusicEnabled) && zox_getv(music, MusicVolume) <= 0;
}

byte zox_tst_music_crossfade_ready(ecs* world) {
    const entity holder = zox_tst_crossfade_holder;
    if (!holder) {
        zox_tst_crossfade_holder = zox_new();
        zox_tst_crossfade_realm = spawn_music(world, prefab_music, 1);
        zox_setv(zox_tst_crossfade_realm, MusicVolume, 0);
        zox_tst_crossfade_menu = spawn_menu_music_on(world, zox_tst_crossfade_holder);
        return 0;
    }
    const entity menu = zox_get_link(world, holder, MenuMusicLink);
    const entity playing = zox_get_link(world, holder, MusicPlayingLink);
    const entity realm = zox_tst_crossfade_realm;
    switch (zox_tst_crossfade_stage) {
        case 0:
            zox_tst_waiting = "the menu music to be playing, fading in";
            if (!zox_valid(menu) || playing != menu || zox_getv(menu, MusicVolume) < 0.2f) {
                return 0;
            }
            zox_tst_check(zox_has(menu, MenuTheme), "the menu music isn't the menu theme");
            zox_tst_check(zox_getv(menu, MusicEnabled), "the menu music isn't playing");
            zox_tst_check(zox_get_children_count(world, menu) > 0, "the menu music has no notes");
            zox_tst_crossfade_seed = zox_getv(menu, Seed);
            zox_tst_crossfade_tune = zox_tst_crossfade_notes(world, menu);
            crossfade_music(world, holder, realm);
            break;
        case 1:
            zox_tst_waiting = "the game's music to be playing, the menu music stopped";
            if (playing != realm || !zox_tst_crossfade_full(world, realm) || !zox_tst_crossfade_stopped(world, menu)) {
                return 0;
            }
            play_menu_music(world, holder);
            break;
        default:
            zox_tst_waiting = "the menu music to fade back in, composed again";
            if (playing != menu || !zox_tst_crossfade_full(world, menu)) {
                return 0;
            }
            zox_tst_check(zox_getv(menu, Seed) != zox_tst_crossfade_seed, "the menu theme came back with its old seed");
            zox_tst_check(!zox_has(menu, Generate) && zox_tst_crossfade_notes(world, menu) != zox_tst_crossfade_tune, "the menu theme wasn't composed again");
            zox_tst_check(zox_tst_crossfade_stopped(world, realm), "the game's music went on with the menu's");
            return 1;
    }
    zox_tst_crossfade_stage++;
    return 0;
}

void zox_tst_music_crossfade_check(ecs* world) {
    (void) world;
}
