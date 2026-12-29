// tst: game_saving, leaving a game writes its journals first, the game whole and still
//  - a journal that can't be written keeps the game in saving (its realm's clock stopped), past the time it says why and stays
//  - cancel gives the game back as it was, nothing taken down
//  - the file written again, the game goes on to its end
//  - bare entities: a game, its realm, a journal of a root linked to the realm (its file read only: a full disk)
//  - run: bash bsh/tst.sh game_saving --module games
#define zox_tst_saving_still_frames 20
static entity zox_tst_saving_game, zox_tst_saving_realm, zox_tst_saving_root;
static FILE* zox_tst_saving_stream;
static int zox_tst_saving_phase, zox_tst_saving_frames;
static byte zox_tst_saving_seen_end;

static void zox_tst_saving_unwritable(ecs* world, byte unwritable) {
    FileLink* file = zox_getm(zox_tst_saving_root, FileLink);
    if (unwritable) {
        fflush(file->value);
        zox_tst_saving_stream = file->value;
        file->value = fopen(zox_tst_path("saving.zox"), "rb");
    } else {
        fclose(file->value);
        file->value = zox_tst_saving_stream;
    }
}

static byte zox_tst_game_saving_ready(ecs* world) {
    zox_tst_progress(zox_tst_saving_phase * 1000 + zox_tst_saving_frames);
    if (!zox_tst_saving_game) {
        const char* path = zox_tst_path("saving.zox");
        remove(path);
        zox_tst_saving_realm = zox_new();
        zox_setv(zox_tst_saving_realm, ClockScale, 1);
        zox_tst_saving_root = zox_new();
        zox_add(zox_tst_saving_root, Saver);
        assign_entity_id(world, zox_tst_saving_root);
        zox_link(world, zox_tst_saving_root, RealmLink, zox_tst_saving_realm);
        zox_tst_check(save_journal_bind(world, zox_tst_saving_root, path), "could not bind the journal");
        zox_tst_saving_game = zox_new();
        zox_add(zox_tst_saving_game, Game);
        zox_setv(zox_tst_saving_game, GameState, zox_game_state_playing);
        zox_setv(zox_tst_saving_game, LastGameState, zox_game_load_end);
        zox_setv(zox_tst_saving_game, GameStateTarget, zox_game_state_playing);
        zox_setv(zox_tst_saving_game, GameStateWait, 0);
        zox_setv(zox_tst_saving_game, GameStateTime, zox_current_time);
        zox_set_link(world, zox_tst_saving_game, RealmLink, zox_tst_saving_realm);
        zox_tst_saving_unwritable(world, 1);
        zox_setv(zox_tst_saving_game, GameStateTarget, zox_game_state_saving);
        return 0;
    }
    const entity game = zox_tst_saving_game;
    const byte state = zox_getv(game, GameState);
    zox_tst_waiting = "the game's next state";
    switch (zox_tst_saving_phase) {
        case 0:     // the journal can't be written: it stays in saving, still
            if (state != zox_game_state_saving) {
                return 0;
            }
            zox_tst_check(zox_getv(zox_tst_saving_realm, ClockScale) == 0 || zox_tst_saving_frames == 0,
                "saving, the realm's clock isn't stopped");
            if (++zox_tst_saving_frames < zox_tst_saving_still_frames) {
                return 0;
            }
            zox_tst_check(!zox_has(game, GameSavingFailed), "it said it failed before its time");
            // its time passed
            zox_setv(game, GameStateTime, zox_current_time - zox_game_saving_time - 1);
            zox_tst_saving_phase = 1;
            return 0;
        case 1:     // it says it failed, and stays
            if (!zox_has(game, GameSavingFailed)) {
                return 0;
            }
            zox_tst_check(zox_getv(game, GameState) == zox_game_state_saving, "it left saving by itself");
            zox_tst_check(zox_get(game, GameSavingError)->value[0], "it failed with no reason");
            zox_tst_check(zox_getv(zox_tst_saving_realm, ClockScale) == 0, "failed, the realm's clock isn't stopped");
            zox_tst_saving_frames = 0;
            zox_tst_saving_phase = 2;
            return 0;
        case 2:     // still there a while, then cancelled
            if (++zox_tst_saving_frames < zox_tst_saving_still_frames) {
                zox_tst_check(zox_getv(game, GameState) == zox_game_state_saving, "failed, it went on to the end");
                return 0;
            }
            game_saving_cancel(world, game);
            zox_tst_saving_phase = 3;
            return 0;
        case 3:     // back as it was
            if (state != zox_game_state_playing) {
                return 0;
            }
            zox_tst_check(zox_getv(zox_tst_saving_realm, ClockScale) == 1, "cancelled, the realm's clock didn't run again");
            zox_tst_check(zox_alive(zox_tst_saving_root) && zox_alive(zox_tst_saving_realm), "cancelled, something was taken down");
            zox_tst_saving_unwritable(world, 0);
            zox_setv(game, GameStateTarget, zox_game_state_saving);
            zox_tst_saving_phase = 4;
            return 0;
        case 4:     // it can be written: it goes on to the end
            if (state == zox_game_state_the_end && !zox_tst_saving_seen_end) {
                zox_tst_saving_seen_end = 1;
                zox_delete(zox_tst_saving_root);     // its realm waits for open journals till then (the unload does it)
                zox_tst_saving_root = 0;
            }
            if (state != zox_game_none) {
                return 0;
            }
            zox_tst_check(zox_tst_saving_seen_end, "it never reached its end");
            zox_delete(game);
            zox_tst_saving_game = 0;
            return 1;
    }
    return 1;
}

static void zox_tst_game_saving_check(ecs* world) {
    (void) world;
}
