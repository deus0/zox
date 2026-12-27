// the way a player asks its 2D character to go, by its move action's stick (its x points left): no longer than 1
static float2 player2_wants(float2 stick) {
    const float2 wants = {
        float_abs(stick.x) > joystick_cutoff_buffer ? -stick.x : 0,
        float_abs(stick.y) > joystick_cutoff_buffer ? stick.y : 0 };
    const float length = sqrtf(wants.x * wants.x + wants.y * wants.y);
    return length > 1 ? (float2) { wants.x / length, wants.y / length } : wants;
}

// from above, a character turns its picture's top to where it walks, by a torque; stood still it stops turning
static void turn_character2(ecs* world, entity e, float2 wants, float steps) {
    float spin = 0;
    if (wants.x || wants.y) {
        const float left = -atan2f(wants.y, wants.x) - zox_getv(e, Rotation2);
        spin = atan2f(sinf(left), cosf(left)) * float_min(turn_rate2, steps);     // the short way round
    }
    Alpha2D* torque = zox_getm(e, Alpha2D);
    torque->value += (spin - zox_getv(e, Torque2D)) * float_min(turn_grip2, steps);
}

// a player walks its 2D character by forces (doc/modules/physics.md)
//  - from above: pushed every way against its drag, topping out at its speed, turned to where it walks
//  - with gravity (a platformer's): pushed along the ground toward its speed, or to a stop, less in the air; its jump let
//    go early is cut short. Its picture, drawn facing right, flips to face where it walks
void controller2_move_system(iter* it) {
    zox_sys_on_begin();
    init_delta_time();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceStick);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZeviceStick, stick);
        const entity player = get_input_action_player(world, e);
        const entity character = zox_get_link(world, player, CharacterLink);
        if (zox_getv(player, PlayerState) != zox_player_state_playing || delta_time <= 0 || !zox_valid(character) ||
            !zox_has(character, Character2D) || zox_has(character, DisableMovement)) {
            continue;
        }
        const float2 wants = player2_wants(stick->value);
        const byte running = devices_get_pressed(get_input_button(world, player, zox_id(ActionRun)));
        const entity terrain = zox_get_link(world, character, TerrainLink);
        const float tile = zox_valid(terrain) && zox_has(terrain, Scale1) ? zox_getv(terrain, Scale1) : 1;
        const float speed = walk_tiles2 * tile * (running ? run_speed2 : 1);
        const float2 velocity = zox_getv(character, Velocity2D);
        Acceleration2D* acceleration = zox_getm(character, Acceleration2D);
        if (!zox_has(character, Gravity2D)) {
            acceleration->value.x += wants.x * speed * friction2D;
            acceleration->value.y += wants.y * speed * friction2D;
            turn_character2(world, character, wants, 1 / (float) delta_time);
            continue;
        }
        if (wants.x) {
            zox_setm(character, FlipX, wants.x < 0);
        }
        const float grip = zox_getv(character, Grounded) ? ground_grip2 : air_grip2;
        acceleration->value.x += (wants.x * speed - velocity.x) * float_min(grip, 1 / (float) delta_time);
        // a touch button's tap isn't held: its jump is whole
        if (velocity.y > 0 && zox_getv(player, DeviceMode) != zox_device_mode_touchscreen &&
            !devices_get_pressed(get_input_button(world, player, zox_id(ActionJump)))) {
            acceleration->value.y += zox_getv(character, Gravity2D).y * jump_cut2;
        }
    }
    zox_sys_on_end();
} zoxd_system(controller2_move_system);
