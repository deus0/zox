// tst: player_states, a player's states in order as its game moves, each change once, on its core Dirty
//  - a bare game and a bare player under it: the game's state changes (its Dirty, players/eve) send the player to loading, paused,
//    playing again and the end, player_state_system steps it on from each (starting to play begin, the pause's and the resume's wait
//    on the clock, the end to the main menu); a character's spawn asks for play trigger as it does
//  - an observer on the player's Dirty records each state as it fires: each one differs from the last
//  - run: bash bsh/tst.sh player_states --module players
#define zox_tst_ps_max 32
static byte zox_tst_ps_states[zox_tst_ps_max];
static int zox_tst_ps_count, zox_tst_ps_stage;
static entity zox_tst_ps_game, zox_tst_ps_player;

static void zox_tst_player_states_event(iter* it) {
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        if (e == zox_tst_ps_player && zox_tst_ps_count < zox_tst_ps_max) {
            zox_tst_ps_states[zox_tst_ps_count++] = state->value;
        }
    }
}

// the game moves to a state: its Dirty is on, as the game's state system leaves it
static void zox_tst_ps_game_to(ecs* world, byte state) {
    zox_setv(zox_tst_ps_game, LastGameState, zox_getv(zox_tst_ps_game, GameState));
    zox_setv(zox_tst_ps_game, GameState, state);
    zox_add(zox_tst_ps_game, Dirty);
}

// the next move, once the player is in a state and the observer has seen it (sooner it would miss it)
static byte zox_tst_ps_seen(byte state) {
    return zox_tst_ps_count && zox_tst_ps_states[zox_tst_ps_count - 1] == state;
}

static byte zox_tst_player_states_ready(ecs* world) {
    zox_tst_step(1.0 / 60);
    zox_tst_progress(zox_tst_ps_stage * 100 + zox_tst_ps_count);
    if (!zox_tst_ps_game) {
        const entity game = zox_tst_ps_game = zox_new();
        zox_add(game, Game);
        zox_setv(game, GameState, zox_game_none);
        zox_setv(game, LastGameState, zox_game_none);
        const entity player = zox_tst_ps_player = zox_new();
        zox_add(player, Player);
        zox_setv(player, PlayerState, zox_player_state_main_menu);
        zox_setv(player, PlayerStateDirty, zox_dirty_end);
        zox_setv(player, PlayerStateTimer, 0);
        zox_set_parent(world, player, game);
        zox_tst_ps_game_to(world, zox_game_terrain_spawn);
        return 0;
    }
    switch (zox_tst_ps_stage) {
        case 0:
            zox_tst_waiting = "the player starting, from loading";
            if (zox_tst_ps_seen(zox_player_state_starting)) {
                zox_setv(zox_tst_ps_player, PlayerStateTarget, zox_player_state_play_trigger);
                zox_tst_ps_stage++;
            }
            return 0;
        case 1:
            zox_tst_waiting = "the player playing";
            if (zox_tst_ps_seen(zox_player_state_playing)) {
                zox_tst_ps_game_to(world, zox_game_state_paused);
                zox_tst_ps_stage++;
            }
            return 0;
        case 2:
            zox_tst_waiting = "the player paused";
            if (zox_tst_ps_seen(zox_player_state_paused)) {
                zox_tst_ps_game_to(world, zox_game_state_playing);
                zox_tst_ps_stage++;
            }
            return 0;
        case 3:
            zox_tst_waiting = "the player playing again";
            if (zox_tst_ps_seen(zox_player_state_playing) && zox_tst_ps_count > 6) {
                zox_tst_ps_game_to(world, zox_game_state_the_end);
                zox_tst_ps_stage++;
            }
            return 0;
        case 4:
            zox_tst_waiting = "the player back in the main menu";
            return zox_tst_ps_seen(zox_player_state_main_menu) && zox_tst_ps_count > 12;
    }
    return 1;
}

static void zox_tst_player_states_check(ecs* world) {
    const byte expected[] = {
        zox_player_state_loading,
        zox_player_state_starting,
        zox_player_state_play_trigger,
        zox_player_state_play_begin,
        zox_player_state_playing,
        zox_player_state_pause_begin,
        zox_player_state_paused,
        zox_player_state_resume_begin,
        zox_player_state_play_trigger,
        zox_player_state_play_begin,
        zox_player_state_playing,
        zox_player_state_the_end,
        zox_player_state_main_menu_begin,
        zox_player_state_main_menu,
    };
    const int expected_count = sizeof(expected) / sizeof(expected[0]);
    char text[256] = "";
    for (int i = 0; i < zox_tst_ps_count; i++) {
        char number[8];
        snprintf(number, sizeof(number), "%s%i", i ? " " : "", zox_tst_ps_states[i]);
        strncat(text, number, sizeof(text) - strlen(text) - 1);
    }
    zox_log("[tst] player_states: [%i] changes [%s]", zox_tst_ps_count, text);
    zox_tst_check(zox_tst_ps_count == expected_count, "[%i] state changes, expected [%i]", zox_tst_ps_count, expected_count);
    for (int i = 0; i < zox_tst_ps_count && i < expected_count; i++) {
        zox_tst_check(zox_tst_ps_states[i] == expected[i], "change [%i] is state [%i], expected [%i]", i, zox_tst_ps_states[i], expected[i]);
    }
    for (int i = 1; i < zox_tst_ps_count; i++) {
        zox_tst_check(zox_tst_ps_states[i] != zox_tst_ps_states[i - 1], "change [%i] repeats state [%i]", i, zox_tst_ps_states[i]);
    }
    zox_delete(zox_tst_ps_game);
}

void zox_tsts_players(ecs* world) {
    zox_on_add(zox_tst_player_states_event, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
    zox_tst_add("player_states", zox_tst_player_states_ready, zox_tst_player_states_check, 10);
    zox_tst_set_setup("player_states", NULL, 1);
}
