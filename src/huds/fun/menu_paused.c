// Leave: the game saves first (games/sys/state.c), its saving screen shows if that takes a moment (pause_canvas.c); then it ends,
//  the screen fading out before the realm goes (huds/eve/end.c)
void button_event_end_game(ecs *world, ClickEventData event) {
    entity game = zox_get_link(world, event.clicker, GameLink);
    if (!zox_valid(game)) {
        zox_loge("Game Invalid in end game");
        return;
    }
    const entity pause_menu = get_pause_menu(world);
    if (zox_valid(pause_menu)) {
        zox_delete(pause_menu);
    }
    if (zox_valid(shared_canvas)) {
        despawn_shared_canvas(world);
    }
    const byte state = zox_getv(game, GameState);
    zox_setv(game, GameStateTarget, state == zox_game_state_playing || state == zox_game_state_paused ?
        zox_game_state_saving : zox_game_state_the_end);
}

// the saving screen's Cancel, or its failed one's Back: the game as it was
void button_event_saving_cancel(ecs* world, ClickEventData event) {
    const entity game = zox_get_link(world, event.clicker, GameLink);
    if (zox_valid(game)) {
        game_saving_cancel(world, game);
    }
}

// the failed screen's Leave: ends the game, what couldn't be written stays as it last saved
void button_event_saving_leave(ecs* world, ClickEventData event) {
    const entity game = zox_get_link(world, event.clicker, GameLink);
    if (zox_valid(game) && zox_getv(game, GameState) == zox_game_state_saving) {
        zox_setv(game, GameStateTarget, zox_game_state_the_end);
    }
}

void pause_resume(ecs *world, entity player) {
    entity game = zox_get_link(world, player, GameLink);
    byte game_state = zox_getv(game, GameState);
    if (!(game_state == zox_game_state_playing || game_state == zox_game_state_paused)) {
        return;
    }
    byte is_paused = game_state == zox_game_state_paused;
    if (is_paused) {
        zox_setv(game, GameStateTarget, zox_game_state_playing);
    }
}

void button_event_return_to_game(ecs *world, ClickEventData event) {
    pause_resume(world, event.clicker);
}
