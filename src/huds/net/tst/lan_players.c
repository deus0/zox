// tst: network_lan_players, Tab held lists who's in the room, on a host and two clients
//  - each has a row for itself and each of the others, by name. Client 1 leaves: the other two lose its row, and only its
//  - the host's screen is split: its second player's list has the same rows, and the host's has one for it
//  - let go, the list is gone. Client 1, in no room, has none though it holds it still
//  - run: bash bsh/tst.sh network_lan_players
static entity zox_tst_lan_players_player = 0, zox_tst_lan_players_character = 0, zox_tst_lan_players_link = 0;
static entity zox_tst_lan_players_canvases[2] = { 0 }, zox_tst_lan_players_actions[2] = { 0 };   // the second's, a split screen's
static byte zox_tst_lan_players_stage = 0;

// the rows of a player's list, only a machine's if it isn't -1. -1 with no list
static int zox_tst_lan_players_rows(ecs* world, int at, int machine) {
    const entity list = zox_get_child_by_id(world, zox_tst_lan_players_canvases[at], zox_id(NetPlayersList));
    if (!list) {
        return -1;
    }
    char name[net_player_name_max] = "";
    if (machine >= 0) {
        generate_name(1000 + machine, name);
    }
    int rows = 0;
    zox_each_child(world, list, zox_id(NetPlayerRow), row) {
        char* text = get_zext_text(zox_get(row, TextData));
        rows += text && !strncmp(text, name, strlen(name));
        free(text);
    }
    return rows;
}

// a bare player with a character of a seed, and the action that holds its list up. Nothing's drawn
static entity zox_tst_lan_players_spawn(ecs* world, entity game, int at, uint seed, entity* character) {
    const entity player = zox_new();
    zox_add(player, Player);
    zox_set_parent(world, player, game);
    *character = zox_new();
    zox_setv(*character, Seed, seed);
    zox_setv(*character, Position3D, float3_zero);
    zox_setv(*character, Rotation3D, float4_identity);
    zox_set_link(world, player, CharacterLink, *character);
    const entity canvas = zox_new();
    zox_add(canvas, Canvas);
    zox_setv(canvas, LayoutSize, ((int2) { 640, 360 }));
    zox_setv(canvas, Layer, 0);
    zox_set_link(world, player, CanvasLink, canvas);
    zox_tst_lan_players_canvases[at] = canvas;
    const entity action = zox_new(), actions = zox_new();     // as the key sets it, under what holds them all
    zox_add(action, ActionPlayers);
    zox_setv(action, ZeviceButton, 0);
    zox_set_parent_non_fragment(world, actions, player);
    zox_set_parent_non_fragment(world, action, actions);
    zox_tst_lan_players_actions[at] = action;
    return player;
}

byte zox_tst_network_lan_players_ready(ecs* world) {
    const byte leaves = zox_tst_machine() == 1, splits = !zox_tst_machine();
    if (zox_tst_lan_players_stage == 0) {
        const entity game = zox_new();
        zox_tst_lan_players_player = zox_tst_lan_players_spawn(world, game, 0, 1000 + zox_tst_machine(), &zox_tst_lan_players_character);
        if (splits) {
            entity character;
            zox_tst_lan_players_spawn(world, game, 1, 1100, &character);
        }
        zox_tst_lan_players_stage = 1;
        return 0;
    }
    if (zox_tst_lan_players_stage == 1) {
        zox_tst_lan_players_link = zox_tst_room_ready(world, zox_tst_lan_players_player, zox_tst_lan_players_character);
        if (!zox_tst_lan_players_link) {
            return 0;
        }
        for (int i = 0; i <= splits; i++) {
            zox_setv(zox_tst_lan_players_actions[i], ZeviceButton, process_input_button(0, 1));
        }
        zox_tst_lan_players_stage = 2;
        return 0;
    }
    if (zox_tst_lan_players_stage == 2) {
        zox_tst_waiting = "a row for everyone";
        for (uint i = 0; i <= zox_tst_clients(); i++) {
            if (zox_tst_lan_players_rows(world, 0, i) != 1 || (splits && zox_tst_lan_players_rows(world, 1, i) != 1)) {
                return 0;
            }
        }
        if (!zox_tst_meet("listed")) {
            return 0;
        }
        zox_tst_check(zox_tst_lan_players_rows(world, 0, -1) == (int) zox_tst_clients() + 1 + splits, "[%i] rows for [%u] players",
            zox_tst_lan_players_rows(world, 0, -1), zox_tst_clients() + 1 + splits);
        if (leaves) {
            net_leave(world, zox_tst_lan_players_player);
        }
        zox_tst_lan_players_stage = 3;
        return 0;
    }
    if (zox_tst_lan_players_stage == 3) {
        zox_tst_waiting = "the one who left to be off the list";
        const int rows = zox_tst_lan_players_rows(world, 0, -1);
        if (rows != (leaves ? -1 : (int) zox_tst_clients() + splits) || (!leaves && zox_tst_lan_players_rows(world, 0, 1)) || !zox_tst_meet("left")) {
            return 0;
        }
        for (int i = 0; i <= splits; i++) {
            zox_setv(zox_tst_lan_players_actions[i], ZeviceButton, 0);
        }
        zox_tst_lan_players_stage = 4;
        return 0;
    }
    zox_tst_waiting = "the list gone as Tab is let go";
    return zox_tst_lan_players_rows(world, 0, -1) == -1 && (!splits || zox_tst_lan_players_rows(world, 1, -1) == -1) && zox_tst_meet("let go");
}

void zox_tst_network_lan_players_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_lan_players_stage == 4, "it got to step [%i] of 4", zox_tst_lan_players_stage);
}
