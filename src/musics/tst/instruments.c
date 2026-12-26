// tst: music_instruments, music's notes made from instrument entities' base sounds sound as the old generated ones
//  - a realm spawns its instruments as it generates (instruments_realm_spawn_system), its children
//  - every note of a realm song of every style at every calm, a battle song of every battle style and 2 menu themes, as long as they're played:
//      its pitch and level against the same note by its instrument's function (zox_tst_compare_notes, sounds/tst)
//  - run: bash bsh/tst.sh music_instruments
static entity zox_tst_music_instruments_realm;
static double zox_tst_music_instruments_budget;

byte zox_tst_music_instruments_ready(ecs* world) {
    if (!zox_tst_music_instruments_realm) {
        zox_tst_music_instruments_budget = zox_instrument_budget_ms;
        zox_instrument_budget_ms = 1000000;     // its base sounds made in a frame or two, not 3 ms of each
        zox_tst_music_instruments_realm = zox_ins(world, prefab_realm);
        realm_generate_start(world, zox_tst_music_instruments_realm);
        return 0;
    }
    zox_tst_waiting = "the realm's instruments";
    return zox_valid(sound_instruments) && zox_tst_instruments_generated(world, sound_instruments);
}

static inline void zox_tst_play_song(zox_tst_played_notes* played, const Song* song) {
    for (uint i = 0; i < song->events_count; i++) {
        const SongEvent event = song->events[i];
        zox_tst_play_note(played, event.instrument, event.note, event.seconds);
    }
}

void zox_tst_music_instruments_check(ecs* world) {
    zox_instrument_budget_ms = zox_tst_music_instruments_budget;
    static zox_tst_played_notes played;
    static Song song;
    // one realm song of every style at every calm, a battle song of every battle style, 2 menu themes
    byte styles[song_styles_count + song_battle_styles_count] = { 0 };
    for (byte style = 0; style < song_styles_count + song_battle_styles_count; style++) {
        const byte battle = style >= song_styles_count;
        for (byte calm = 0; calm <= (battle ? 0 : song_calm_max); calm++) {
            const lint seed = realm_song_seed(style + 1, calm);
            compose_song((uint) seed, song_style_lead(style, seed, calm), style, calm, &song);
            zox_tst_play_song(&played, &song);
            styles[style]++;
        }
    }
    for (uint i = 1; i <= 2; i++) {
        compose_menu_theme(i, &song);
        zox_tst_play_song(&played, &song);
    }
    for (byte style = 0; style < song_styles_count + song_battle_styles_count; style++) {
        zox_tst_check(styles[style], "no song of style [%i] was played", style);
    }
    zox_tst_check(zox_get_parent(world, sound_instruments) == zox_tst_music_instruments_realm,
        "the instruments aren't the realm's children");
    zox_tst_compare_notes(world, sound_instruments, &played);
}
