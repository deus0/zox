// tst: action_shortcuts and action_wheel, a player steps through its actions or picks one (controllers3/sys/actions.c)
//  - a bare player, its character with an actionbar of ten, and the bar's ui (ten frames in a grid), no terrain
//  - action_shortcuts: a pick action names a place, the step next and back actions move one on, round at the ends,
//      the picked frame is the one lit; a step held on isn't a new one
//  - action_wheel: a wheel notch steps the action only while the mouse is locked and gameplay's map has the wheel,
//      an orbit camera's map takes it to zoom instead
#define zox_tst_as_slots 10
static entity zox_tst_as_frames[zox_tst_as_slots];

static entity zox_tst_as_player(ecs* world, entity* character) {
    const entity player = zox_new(), canvas = zox_new(), window = zox_new(), scrollview = zox_new(), grid = zox_new();
    const entity bar = zox_new();
    zox_add(player, Player);
    *character = zox_new();
    zox_setv(*character, ActionIndex, 5);
    zox_add(bar, Actionbar);
    zox_set_parent(world, bar, *character);
    zox_set_link(world, player, CharacterLink, *character);
    zox_set_link(world, *character, PlayerLink, player);
    zox_set_link(world, player, CanvasLink, canvas);
    zox_add(window, MenuActions);
    zox_set_parent(world, window, canvas);
    zox_set_link(world, window, ScrollviewLink, scrollview);
    zox_set_link(world, scrollview, ListUILink, grid);
    for (byte i = 0; i < zox_tst_as_slots; i++) {
        zox_set_parent(world, zox_new(), bar);
        const entity frame = zox_new();
        zox_add(frame, ActionFrame);
        zox_setv(frame, ChildIndex, i);
        zox_setv(frame, ActiveState, i == 5);
        zox_set_parent(world, frame, grid);
        zox_tst_as_frames[i] = frame;
    }
    return player;
}

// only the frame at index is lit
static byte zox_tst_as_lit_only(ecs* world, int index) {
    for (int i = 0; i < zox_tst_as_slots; i++) {
        if ((zox_getv(zox_tst_as_frames[i], ActiveState) != 0) != (i == index)) {
            return 0;
        }
    }
    return 1;
}

static void zox_tst_as_press(ecs* world, entity action, byte held) {
    zox_setv(action, ZeviceButton, held == 2 ? process_input_button(process_input_button(0, 1), 1) : process_input_button(0, held));
    zox_run(world, zox_id(actions_shortcut_system));
}

static void zox_tst_action_shortcuts_check(ecs* world) {
    entity character;
    const entity player = zox_tst_as_player(world, &character);
    const entity actions = spawn_input_actions(world, player);
    const entity pick = get_input_action(world, player, zox_id(ActionPick));
    const entity next = get_input_action(world, player, zox_id(ActionStepNext));
    const entity back = get_input_action(world, player, zox_id(ActionStepBack));
    zox_tst_check(actions && pick && next && back, "the player has no pick or step actions");
    for (byte i = 0; i < zox_tst_as_slots; i++) {
        zox_setv(pick, ZeviceStick, ((float2) { i, 0 }));
        zox_tst_as_press(world, pick, 1);
        zox_tst_check(zox_getv(character, ActionIndex) == i && zox_tst_as_lit_only(world, i), "picking [%i] gave action [%i]", i,
            zox_getv(character, ActionIndex));
        zox_tst_as_press(world, pick, 0);
    }
    zox_setm(character, ActionIndex, 9);
    zox_tst_as_press(world, next, 1);
    zox_tst_check(zox_getv(character, ActionIndex) == 0 && zox_tst_as_lit_only(world, 0), "the step after the last is [%i], not the first",
        zox_getv(character, ActionIndex));
    zox_tst_as_press(world, next, 2);
    zox_tst_check(zox_getv(character, ActionIndex) == 0, "a step held on stepped again to [%i]", zox_getv(character, ActionIndex));
    zox_tst_as_press(world, next, 0);
    zox_tst_as_press(world, back, 1);
    zox_tst_check(zox_getv(character, ActionIndex) == 9 && zox_tst_as_lit_only(world, 9), "the step back from the first is [%i], not the last",
        zox_getv(character, ActionIndex));
    zox_tst_as_press(world, back, 0);
    zox_tst_as_press(world, back, 1);
    zox_tst_check(zox_getv(character, ActionIndex) == 8 && zox_tst_as_lit_only(world, 8), "a step back from the last is [%i]",
        zox_getv(character, ActionIndex));
}

// a wheel notch up, the actions filled as a frame does, then the readers
static void zox_tst_aw_notch(ecs* world, entity player, entity wheel) {
    zox_setm(wheel, ZeviceWheel, ((int2) { 0, 1 }));
    fill_input_actions(world, zox_get_child_by_id(world, player, zox_id(InputActions)));
    zox_run(world, zox_id(actions_shortcut_system));
    zox_setm(wheel, ZeviceWheel, int2_zero);
}

static void zox_tst_action_wheel_check(ecs* world) {
    entity character;
    const entity player = zox_tst_as_player(world, &character);
    const entity mouse = spawn_mouse(world);
    zox_set_parent(world, mouse, player);
    zox_remove(mouse, Disabled);
    spawn_input_actions(world, player);
    set_input_map(world, player, zox_id(MapGameplay), 1);
    const entity wheel = zox_get_child_by_id(world, mouse, zox_id(ZevicePointer));
    zox_setm(mouse, MouseLock, 1);
    zox_tst_aw_notch(world, player, wheel);
    zox_tst_check(zox_getv(character, ActionIndex) == 6 && zox_tst_as_lit_only(world, 6), "a notch up with the mouse locked gave action [%i]",
        zox_getv(character, ActionIndex));
    zox_setm(mouse, MouseLock, 0);
    zox_tst_aw_notch(world, player, wheel);
    zox_tst_check(zox_getv(character, ActionIndex) == 6, "a notch with the mouse unlocked stepped to [%i]", zox_getv(character, ActionIndex));
    zox_setm(mouse, MouseLock, 1);
    set_input_map(world, player, zox_id(MapOrbitCamera), 1);
    zox_tst_aw_notch(world, player, wheel);
    zox_tst_check(zox_getv(character, ActionIndex) == 6, "a notch with an orbit camera stepped to [%i], it zooms",
        zox_getv(character, ActionIndex));
    zox_tst_check(float2_length(zox_getv(get_input_action(world, player, zox_id(ActionZoom)), ZeviceStick)) > 0, "a notch with an orbit camera didn't zoom");
}

static byte zox_tst_action_shortcuts_ready(ecs* world) {
    return zox_alive(prefab_input_actions) && zox_alive(prefab_mouse);
}

static void zox_tsts_action_shortcuts(ecs* world) {
    (void) world;
    zox_tst_add("action_shortcuts", zox_tst_action_shortcuts_ready, zox_tst_action_shortcuts_check, 10);
    zox_tst_set_setup("action_shortcuts", NULL, 1);
    zox_tst_add("action_wheel", zox_tst_action_shortcuts_ready, zox_tst_action_wheel_check, 10);
    zox_tst_set_setup("action_wheel", NULL, 1);
}
