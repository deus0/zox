// tst: dialogue_talk, a character asks to talk (TriggerTalk) to who it targets, its dialogue opens, is said and ends
//  - a player on the fixture canvas, its character and another with two lines, bare: no camera, body, combat or ai (a
//    2D game's have none)
//  - it isn't answered: nothing to say, the other fighting, dead or fading out, the player not playing
//  - asked to leave (TriggerLeave), a talk exits, its player in it; one still opening doesn't, nor does the ask stay
//  - answered: its window on the canvas, the player talking (dialogue_active), its character held still
//  - each line passed on, the window goes and the player plays again (play_trigger), its character let go
//  - run: bash bsh/tst.sh dialogue_talk
static entity zox_tst_dt_player, zox_tst_dt_character, zox_tst_dt_other;

static byte zox_tst_dt_answered(ecs* world) {
    zox_setv(zox_tst_dt_character, Target, zox_tst_dt_other);
    zox_add(zox_tst_dt_character, TriggerTalk);
    zox_tst_check(!zox_has(zox_tst_dt_character, TriggerTalk), "its ask is still there");
    return zox_getv(zox_tst_dt_player, PlayerState) != zox_player_state_playing;
}

static void zox_tst_dt_refused(ecs* world) {
    const entity player = zox_tst_dt_player, other = zox_tst_dt_other;
    zox_tst_check(!zox_tst_dt_answered(world), "one with nothing to say answered");
    char* lines[] = { "Hello there!", "Mind the water." };
    zox_link(world, other, Dialogue, spawn_dialogue_tree_texts(world, other, lines, 2).x);
    zox_setv(other, CombatState, zox_combat_battle);
    zox_tst_check(!zox_tst_dt_answered(world), "one fighting answered");
    zox_remove(other, CombatState);
    zox_add(other, MeshFadeOut);
    zox_tst_check(!zox_tst_dt_answered(world), "one fading out answered");
    zox_remove(other, MeshFadeOut);
    zox_add(other, Dead);
    zox_tst_check(!zox_tst_dt_answered(world), "one dead answered");
    zox_remove(other, Dead);
    zox_setv(player, PlayerState, zox_player_state_paused);
    zox_tst_dt_answered(world);
    zox_tst_check(zox_getv(player, PlayerState) == zox_player_state_paused, "paused, it talks");
    zox_setv(player, PlayerState, zox_player_state_playing);
}

// whether a character's talk exits as it asks to leave with its player in a state
static byte zox_tst_dt_leaves(ecs* world, byte state) {
    const entity process = zox_new();
    zox_setv(process, NodeExit, 0);
    zox_link(world, zox_tst_dt_character, DialogueProcess, process);
    zox_setv(zox_tst_dt_player, PlayerState, state);
    zox_add(zox_tst_dt_character, TriggerLeave);
    zox_tst_check(!zox_has(zox_tst_dt_character, TriggerLeave), "its ask to leave is still there");
    const byte exits = zox_getv(process, NodeExit) && zox_has(process, TriggerExit);
    zox_delete(process);
    zox_setv(zox_tst_dt_player, PlayerState, zox_player_state_playing);
    return exits;
}

static byte zox_tst_dialogue_talk_ready(ecs* world) {
    static int step, passed;
    static entity window, said;
    zox_tst_progress(step * 10 + passed);
    const entity process = step ? zox_get_link(world, zox_tst_dt_character, DialogueProcess) : 0;
    switch (step) {
        case 0: {
            zox_tst_waiting = "the fixture canvas";
            const entity canvas = zox_tst_ui_fixture_canvas(world);
            if (!canvas) {
                return 0;
            }
            zox_tst_dt_player = zox_new();
            zox_tst_dt_character = zox_new();
            zox_tst_dt_other = zox_new();
            set_ZoxName(world, zox_tst_dt_other, "villager");
            zox_setv(zox_tst_dt_player, PlayerState, zox_player_state_playing);
            zox_set_link(world, zox_tst_dt_player, CanvasLink, canvas);
            zox_set_link(world, zox_tst_dt_player, CharacterLink, zox_tst_dt_character);
            zox_set_link(world, zox_tst_dt_character, PlayerLink, zox_tst_dt_player);
            zox_set_link(world, canvas, PlayerLink, zox_tst_dt_player);
            zox_tst_dt_refused(world);
            zox_tst_check(!zox_tst_dt_leaves(world, zox_player_state_dialogue_begin), "a talk still opening was left");
            zox_tst_check(zox_tst_dt_leaves(world, zox_player_state_dialogue_active), "asked to leave, its talk goes on");
            zox_tst_check(zox_tst_dt_answered(world), "it wasn't answered");
            break;
        }
        case 1:
            zox_tst_waiting = "its window, the player talking";
            window = zox_valid(process) ? zox_get_link(world, process, DialogueUI) : 0;
            if (!zox_valid(window) || zox_getv(zox_tst_dt_player, PlayerState) != zox_player_state_dialogue_active) {
                return 0;
            }
            zox_tst_check(zox_has(zox_tst_dt_character, DisableMovement), "talking, its character isn't held still");
            break;
        case 2: {
            zox_tst_waiting = "each line said, passed on";
            const entity node = zox_valid(process) ? zox_get_link(world, process, CurrentNodeLink) : 0;
            if (node && node != said) {
                said = node;
                passed++;
                delayed_node_end(world, process);
            }
            if (zox_valid(process)) {
                return 0;
            }
            zox_tst_check(passed == 2, "[%i] lines said, expected [2]", passed);
            break;
        }
        case 3:
            zox_tst_waiting = "the window gone, the player playing again";
            if (zox_valid(window) || zox_getv(zox_tst_dt_player, PlayerState) != zox_player_state_play_trigger) {
                return 0;
            }
            zox_tst_check(!zox_has(zox_tst_dt_character, DisableMovement), "the talk over, its character's still held");
            zox_delete(zox_tst_dt_player);
            zox_delete(zox_tst_dt_character);
            zox_delete(zox_tst_dt_other);
            return 1;
    }
    step++;
    return 0;
}
