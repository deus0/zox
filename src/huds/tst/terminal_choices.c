// tst: terminal_choices, a game told in text on the ui: its choices are buttons a gamepad selects and presses, down and A the
//  second of them, then its button is gone
//  - run: bash bsh/tst.sh terminal_choices
static entity zox_tst_choices[2];
static int zox_tst_choice_picked = 0;

static void zox_tst_choice_picked_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_tst_choice_picked = zox_getv(it->entities[i], IntValue);
    }
}

static byte zox_tst_terminal_choices_ready(ecs* world) {
    static entity panel, button;
    static int step = 0, frames = 0;
    const entity canvas = zox_tst_ui_fixture_canvas(world);
    if (!canvas) {
        return 0;
    }
    if (!step) {
        zox_on_add(zox_tst_choice_picked_event, [none] terminals.ChoicePicked);
        zox_tst_pad = zox_tst_spawn_pad(world, dbg_player);
        zox_remove(zox_tst_pad, Disabled);
        panel = spawn_game_terminal(world, canvas, dbg_player);
        zox_tst_choices[0] = terminal_offer(world, panel, "stay", 1);
        zox_tst_choices[1] = terminal_offer(world, panel, "go", 2);
        terminal_offered(world, panel, zox_tst_choices[1]);
        step++;
        return 0;
    }
    zox_setv(dbg_player, DeviceMode, zox_device_mode_gamepad);
    memset(zox_tst_pad_held, 0, sizeof(zox_tst_pad_held));
    zox_tst_pad_stick = float2_zero;
    if (zox_tst_choice_picked && zox_valid(button)) {
        zox_tst_waiting = "the pressed button gone";
        return 0;
    }
    if (zox_tst_choice_picked) {
        zox_tst_check(zox_tst_choice_picked == 2, "down and A picked choice %i, not the second", zox_tst_choice_picked);
        zox_tst_check(!terminal_choices(world, panel), "a choice picked left the other");
        return 1;
    }
    const entity target = zox_getv(zox_tst_pad, Target);
    const entity selected = zox_valid(target) ? zox_get_link(world, target, ValueLink) : 0;
    zox_tst_waiting = !selected ? "the first choice selected" : selected == zox_tst_choices[0] ? "down to select the second" : "A to press it";
    if (selected && ++frames % 8 == 0) {       // let go between presses
        if (selected == zox_tst_choices[0]) {
            zox_tst_pad_stick = (float2) { 0, -1 };
        } else {
            zox_tst_pad_held[zox_btn_a] = 1;
            button = target;
        }
    }
    return 0;
}
