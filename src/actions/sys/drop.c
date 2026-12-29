// a player drops what its picked actionbar slot holds: let go in a tap it drops one, held drop_hold_time it drops the lot
//  once, not again till it is pressed anew (DropPressed, eve/drop.c)
#define drop_hold_time 0.5     // seconds
void player_drop_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceButton);
    zox_sys_in(DropPressed);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZeviceButton, button);
        zox_sys_i(DropPressed, pressed);
        const byte held = devices_get_pressed(button->value);
        if (held && zox_current_time < pressed->value + drop_hold_time) {
            continue;
        }
        zox_remove(e, DropPressed);
        const entity character = zox_get_link(world, get_input_action_player(world, e), CharacterLink);
        if (!zox_valid(character) || zox_has(character, Dead)) {
            continue;
        }
        drop_slot_item(world, character, get_picked_slot(world, character), held ? max_stack_quantity : 1);
    }
    zox_sys_on_end();
} zoxd_system(player_drop_system);
