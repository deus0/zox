#define view_dolly_seconds 0.15f    // of its speed a notch

// a hold ends as its button's let go, or its picture's closed; a mouse the game has locked is on no viewer
static void view_hold_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceButton);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZeviceButton, button);
        const entity player = get_input_action_player(world, e);
        const byte on = zox_valid(zox_get_link(world, player, ViewerLink));
        const byte held = viewer_map_on(world, player, zox_id(MapViewerHeld));
        if (held && (!on || !devices_get_pressed(button->value))) {
            viewer_hold(world, player, 0);
            viewer_point(world, player, viewer_under_mouse(world, player));
        }
        viewer_map_set(world, player, zox_id(MapViewer), on && (held || !viewer_mouse_locked(world, player)));
    }
    zox_sys_on_end();
} zoxd_system(view_hold_system);

static void view_look_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZevicePointerDelta);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(ZevicePointerDelta, pixels);
        if (pixels->value.x || pixels->value.y) {
            viewer_turn(world, viewer_action_camera(world, it->entities[i]), pixels->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(view_look_system);

static void view_fly_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceStick);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(ZeviceStick, push);
        if (push->value.x || push->value.y) {
            viewer_fly(world, viewer_action_camera(world, it->entities[i]), (float3) { push->value.x, 0, -push->value.y }, zox_delta_time);
        }
    }
    zox_sys_on_end();
} zoxd_system(view_fly_system);

static void view_lift_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceStick);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(ZeviceStick, push);
        if (push->value.y) {
            viewer_fly(world, viewer_action_camera(world, it->entities[i]), (float3) { 0, push->value.y, 0 }, zox_delta_time);
        }
    }
    zox_sys_on_end();
} zoxd_system(view_lift_system);

static void view_dolly_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceStick);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(ZeviceStick, notches);
        if (notches->value.y) {
            viewer_fly(world, viewer_action_camera(world, it->entities[i]), (float3) { 0, 0, -notches->value.y }, view_dolly_seconds);
        }
    }
    zox_sys_on_end();
} zoxd_system(view_dolly_system);

static void view_speed_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceStick);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(ZeviceStick, notches);
        if (notches->value.y) {
            viewer_quicken(world, viewer_action_camera(world, it->entities[i]), notches->value.y);
        }
    }
    zox_sys_on_end();
} zoxd_system(view_speed_system);
