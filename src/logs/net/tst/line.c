// tst: chat_line, a line typed in the game is said, and the keys are its own till it's closed
//  - T opens the field and gives it the keyboard. Typed with W down, the player's move action isn't pressed
//  - Enter says it and closes the field, a line longer than the log is wide goes on in the next
//  - T and Escape: nothing's said
//  - run: bash bsh/tst.sh chat_line
static const char* zox_tst_chat_line_typed = "over by the well there is a door that was shut before now";
static entity zox_tst_chat_line_keyboard = 0;
static int zox_tst_chat_line_stage = 0;
static byte zox_tst_chat_line_moved = 0;

static void zox_tst_chat_line_key(ecs* world, byte key, byte down) {
    keyboard_set_key(world, keyboard_get_key(world, zox_tst_chat_line_keyboard, key), down);
}

static byte zox_tst_chat_line_ready(ecs* world) {
    const entity player = zox_players[0];
    const entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
    zox_tst_waiting = "the player's canvas";
    if (!zox_valid(canvas)) {
        return 0;
    }
    zox_tst_progress(zox_tst_chat_line_stage);
    const entity field = zox_get_child_by_id(world, canvas, zox_id(ChatField));
    const byte focused = field && input_field_focus == field;
    switch (zox_tst_chat_line_stage) {
        case 0: {
            const entity character = zox_new();
            zox_set_link(world, character, PlayerLink, player);
            zox_set_link(world, player, CharacterLink, character);
            spawn_game_log(world, character, player);
            zox_tst_chat_line_keyboard = zox_get_child_by_id(world, player, zox_id(Keyboard));
            if (!zox_tst_chat_line_keyboard) {
                zox_tst_chat_line_keyboard = spawn_keyboard(world, prefab_keyboard);
                zox_set_parent_non_fragment(world, zox_tst_chat_line_keyboard, player);
            }
            zox_remove(zox_tst_chat_line_keyboard, Disabled);
            set_input_map(world, player, zox_id(MapGameplay), 1);
            break;
        }
        case 1:
        case 5:
            zox_tst_chat_line_key(world, zox_key_t, 1);
            break;
        case 2:
        case 6:
            zox_tst_waiting = "T to open the field";
            if (!focused) {
                return 0;
            }
            zox_tst_chat_line_key(world, zox_key_t, 0);
            zox_tst_chat_line_key(world, zox_key_w, 1);
            add_text_typed(zox_tst_chat_line_typed);
            break;
        case 3:
        case 7: {
            zox_tst_waiting = "what's typed in it";
            char* text = input_field_value(world, field);
            const byte there = !strcmp(text, zox_tst_chat_line_typed);
            free(text);
            if (!there) {
                return 0;
            }
            const float2 move = zox_getv(get_input_action(world, player, zox_id(ActionMove)), ZeviceStick);
            zox_tst_chat_line_moved |= move.x || move.y;
            zox_tst_chat_line_key(world, zox_key_w, 0);
            zox_tst_chat_line_key(world, zox_tst_chat_line_stage == 3 ? zox_key_enter : zox_key_escape, 1);
            break;
        }
        case 4:
        case 8:
            zox_tst_waiting = "the field to close";
            if (field) {
                return 0;
            }
            zox_tst_chat_line_key(world, zox_key_enter, 0);
            zox_tst_chat_line_key(world, zox_key_escape, 0);
            if (zox_tst_chat_line_stage == 8) {
                return 1;
            }
            break;
    }
    zox_tst_chat_line_stage++;
    return 0;
}

static void zox_tst_chat_line_check(ecs* world) {
    zox_tst_check(!zox_tst_chat_line_moved, "W moved the player while a line was typed");
    const entity character = zox_get_link(world, zox_players[0], CharacterLink);
    const ordered_children entries = zox_get_ordered_children(world, zox_get_child_by_id(world, character, zox_id(GameLog)));
    char said[256] = "";
    for (int i = 0; i < entries.length; i++) {
        char* text = get_zext_text(zox_get(entries.value[i], TextData));
        zox_tst_check(strlen(text) <= chat_columns, "a line of [%i] characters, wider than the log", (int) strlen(text));
        snprintf(said + strlen(said), sizeof(said) - strlen(said), "%s%s", i ? " " : "", text);
        free(text);
    }
    char expected[256];
    snprintf(expected, sizeof(expected), "You: %s", zox_tst_chat_line_typed);
    zox_tst_check(entries.length == 2 && !strcmp(said, expected), "[%i] lines in the log, [%s]", entries.length, said);
}
