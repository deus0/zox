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

static void process_launch_games(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "games"), argv)) {
            process_arguments_games(world, argv, 3);
        }
    }
}

// others go by a realm's time, or no more: a game paused in it already runs on, or stops
static void realm_keeps_time_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity realm = it->entities[i];
        zox_each_begin(Game);
            if (zox_get_link(world, e, RealmLink) == realm) {
                game_realm_clock(world, e, zox_getv(e, GameState), it->event == EcsOnAdd);
            }
        zox_each_end();
    }
}

void zox_events_games(ecs* world) {
    zox_on_add(realm_keeps_time_event, [none] timing.KeepsTime, [none] realms.Realm);
    zox_observer(realm_keeps_time_event, EcsOnRemove, [none] timing.KeepsTime, [none] realms.Realm);
    zox_on_add(process_launch_games, [none] args.ArgInvoke);
    zox_on_add(game_state_realm_clock, [in] games.GameState, [none] games.Game, [none] core.Dirty);
    zox_on_add(game_state_empty_tables, [in] games.GameState, [none] games.Game, [none] core.Dirty);
}
