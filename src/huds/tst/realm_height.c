// tst: realm_height, a new realm's World Height slider (huds/ins/realm_new.c) sets the realm entered, saved with it
//  - main menu > new game: its slider stepped twice as a gamepad does, the realm's WorldHeight up by 2, the default as it was
//  - its Voxel Trees switch there only in a game with both kinds (world_trees_choice), off: the realm has WorldBlockTrees
//  - another seed typed and entered: the realm made again with that seed has both too, and its realm.txt, and no other realm is left
//  - run: bash bsh/tst.sh realm_height
static byte zox_tst_rheight_stage = 0;
static byte zox_tst_rheight_picked = 0;
#define zox_tst_rheight_seed 4321

// the menu's one slider, on its World tab
static entity zox_tst_rheight_slider(ecs* world, entity e) {
    if (zox_has(e, SliderLabel)) {
        return e;
    }
    iter it = zox_children(world, e);
    entity found = 0;
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count && !found; i++) {
            found = zox_tst_rheight_slider(world, it.entities[i]);
        }
    }
    return found;
}

// the menu's one switch, on its World tab
static entity zox_tst_rheight_switch(ecs* world, entity e) {
    if (zox_has(e, ToggleEvent)) {
        return e;
    }
    iter it = zox_children(world, e);
    entity found = 0;
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count && !found; i++) {
            found = zox_tst_rheight_switch(world, it.entities[i]);
        }
    }
    return found;
}

static byte zox_tst_realm_height_ready(ecs* world) {
    const entity player = zox_players[0];
    const entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
    const entity game = zox_valid(player) ? zox_get_link(world, player, GameLink) : 0;
    zox_tst_waiting = "the player's canvas";
    if (!zox_valid(canvas) || !zox_valid(game)) {
        return 0;
    }
    zox_tst_progress(zox_tst_rheight_stage);
    const entity menu = zox_tst_menu(world, canvas, zox_id(MenuNewRealm));
    const entity realm = zox_get_link(world, game, RealmLink);
    if (zox_tst_rheight_stage == 0) {
        world_trees_choice = 1;
        zox_tst_waiting = "the main menu";
        if (!zox_tst_main_menu(world, player, canvas)) {
            return 0;
        }
        if (!zox_tst_menus_click(world, player, zox_tst_menu(world, canvas, zox_id(MenuMain)), &button_event_new_game, "new game")) {
            return 1;
        }
    } else if (zox_tst_rheight_stage == 1) {
        zox_tst_waiting = "the new realm menu, its slider";
        const entity slider = zox_valid(menu) ? zox_tst_rheight_slider(world, menu) : 0;
        if (!zox_valid(slider) || !zox_valid(realm)) {
            return 0;
        }
        const byte before = zox_getv(realm, WorldHeight);
        zox_tst_check(before == world_height_default, "a new realm is [%i] tall, not [%i]", before, world_height_default);
        navigation_slider_step(world, player, slider, 1);
        navigation_slider_step(world, player, slider, 1);
        zox_tst_rheight_picked = zox_getv(realm, WorldHeight);
        zox_tst_check(zox_tst_rheight_picked == before + 2 && world_height_default == before,
            "two steps of its slider made it [%i] from [%i], the default [%i]", zox_tst_rheight_picked, before, world_height_default);
        const entity trees = zox_tst_rheight_switch(world, menu);
        zox_tst_check(zox_valid(trees), "the new realm menu has no switch for its trees");
        if (!zox_valid(trees)) {
            return 1;
        }
        zox_tst_check(zox_getv(trees, ActiveState) && !zox_has(realm, WorldBlockTrees), "a new realm starts with trees of blocks");
        zox_tst_check(color_equals(zox_getv(trees, OutlineColor), zox_getv(trees, ActiveColor)), "its switch is on and doesn't show it");
        zox_getv(trees, ToggleEvent)(world, &(ToggleEventData) { .e = trees, .player = player, .value = 0 });
        zox_tst_check(zox_has(realm, WorldBlockTrees), "its switch off left the realm its voxel trees");
        entity name = 0, seed = 0;
        menu_new_realm_fields(world, menu, &name, &seed);
        zox_tst_check(zox_valid(seed), "the new realm menu has no seed field");
        if (!zox_valid(seed)) {
            return 1;
        }
        char text[16];
        snprintf(text, sizeof(text), "%i", zox_tst_rheight_seed);
        input_field_set_value(world, seed, text);
        if (!zox_tst_menus_click(world, player, menu, &on_confirmed_new_realm, "enter")) {
            return 1;
        }
    } else {
        zox_tst_waiting = "the realm entered, its folder made";
        const FolderPath* path = zox_valid(realm) ? zox_get(realm, FolderPath) : NULL;
        RealmInfo info;
        if (!path || !path->value[0] || !load_realm_info(path->value, &info)) {
            return 0;
        }
        zox_tst_check(zox_getv(realm, Seed) == zox_tst_rheight_seed && zox_getv(realm, WorldHeight) == zox_tst_rheight_picked,
            "the realm entered has seed [%lld] and is [%i] tall, not [%i]", (long long) zox_getv(realm, Seed), zox_getv(realm, WorldHeight), zox_tst_rheight_picked);
        zox_tst_check(zox_has(realm, WorldBlockTrees) && info.block_trees, "the realm entered has trees of blocks [%i], its realm.txt [%i]",
            zox_has(realm, WorldBlockTrees), info.block_trees);
        int realms = 0;
        zox_each_begin(Realm);
            realms += !zox_is_prefab(e);
        zox_each_end();
        zox_tst_check(realms == 1, "[%i] realms are left, not only the one entered", realms);
        zox_tst_check(info.height == zox_tst_rheight_picked, "its realm.txt says [%i] tall, not [%i]", info.height, zox_tst_rheight_picked);
        return 1;
    }
    zox_tst_rheight_stage++;
    return 0;
}

static void zox_tst_realm_height_check(ecs* world) {
    (void) world;
}
