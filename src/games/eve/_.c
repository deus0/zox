// how a program boots, a game registers one: this, or the start menu's (huds, game_menu_at_boot_event)
//  - zox_on_add(game_play_at_boot_event, [in] games.GameState, [none] games.Game, [none] core.Dirty)
//  - straight into a new realm, no menu, no save folder of its own
void game_play_at_boot_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GameState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GameState, state);
        if (state->value == zox_game_boot) {
            spawn_new_realm(world, e);
            zox_setv(e, GameStateTarget, zox_game_load_start);
        }
    }
}
