void delay_enter_new_realm(ecs *world, entity player);

void button_event_new_game(ecs *world, ClickEventData event) {
    entity player = event.clicker;
    entity canvas = zox_get_link(world, player, CanvasLink);
    if (!zox_valid(canvas)) {
        return;
    }
    main_menu_leave(world, event);
    spawn_new_realm(world, zox_get_parent(world, player));
    // the new realm menu, 3D on 3D huds (spawn_window_list): its name and seed typed (todo: XR has no keyboard yet,
    //  Randomise and Enter work), or randomised
    delay_event(world, &delay_spawn_menu_new_realm, player, 0.01);
}

void delay_enter_new_realm(ecs *world, entity player) {
    enter_new_realm(world, player, NULL);
}

// --autostart: skips the menus, and enters a new realm
//  - waits for the player to be parented to its game, as that's deferred on spawn
void autostart_new_realm(ecs *world, entity player) {
    if (!zox_valid(player)) {
        return;
    }
    if (!zox_valid(zox_get_parent(world, player))) {
        delay_event(
            world,
            &autostart_new_realm,
            player,
            0.1);
        return;
    }
    zox_logv("+ [autostart] entering a new realm");
    spawn_new_realm(world, zox_get_parent(world, player));
    delay_event(
        world,
        &delay_enter_new_realm,
        player,
        0.01);
}

// --continue: skips the menus, continues the newest save (as Continue, its newest picked, then confirmed), a new
//  realm if there's none
void autostart_continue(ecs* world, entity player) {
    if (!zox_valid(player)) {
        return;
    }
    if (!zox_valid(zox_get_parent(world, player))) {
        delay_event(world, &autostart_continue, player, 0.1);
        return;
    }
    char* path = newest_save_path();
    if (!path) {
        zox_logv("+ [continue] no save, a new realm");
        autostart_new_realm(world, player);
        return;
    }
    zox_logv("+ [continue] the newest save [%s]", path);
    const entity game = zox_get_link(world, player, GameLink);
    load_save_realm(world, game, path);
    free(path);
    zox_set(game, GameStateTarget, { zox_game_load_start });
}
