// A player's hold of a viewer: the right mouse button pressed on its picture, till it's let go
//  - MapViewer is on while its mouse is on one, MapViewerHeld over it while it's held (view_hold_system)
//  - held, the mouse is locked: it's warped to the window's middle, so what's under it doesn't count till it's let go

static byte viewer_map_on(ecs* world, entity player, entity map) {
    const entity actions = zox_get_child_by_id(world, player, zox_id(InputActions));
    return actions && zox_is_linked(world, actions, InputMapLinks, map);
}

static void viewer_map_set(ecs* world, entity player, entity map, byte is_on) {
    if (viewer_map_on(world, player, map) != is_on) {
        set_input_map(world, player, map, is_on);
    }
}

static byte viewer_mouse_locked(ecs* world, entity player) {
    const entity mouse = zox_get_child_by_id(world, player, zox_id(Mouse));
    return mouse && zox_getv(mouse, MouseLock);
}

static void viewer_hold(ecs* world, entity player, byte held) {
    const entity mouse = zox_get_child_by_id(world, player, zox_id(Mouse));
    viewer_map_set(world, player, zox_id(MapViewerHeld), held);
    if (mouse) {
        zox_setm(mouse, MouseLock, held);
    }
}

// the picture its mouse is on, 0 without one
static entity viewer_under_mouse(ecs* world, entity player) {
    const entity mouse = zox_get_child_by_id(world, player, zox_id(Mouse));
    const entity pointer = mouse ? zox_get_child_by_id(world, mouse, zox_id(ZevicePointer)) : 0;
    const entity under = pointer ? zox_getv(pointer, Target) : 0;
    return zox_valid(under) && zox_has(under, ViewerPicture) ? under : 0;
}

// the player's mouse is on a picture, 0 for none
static void viewer_point(ecs* world, entity player, entity picture) {
    if (picture) {
        zox_set_link(world, player, ViewerLink, picture);
    } else {
        zox_unlink_all(world, player, ViewerLink);
    }
}

// the camera an action's player moves, 0 without one: an action is its player's, only this link says which camera it's for,
//  so the systems of the actions (sys/move.c) reach theirs here
static entity viewer_action_camera(ecs* world, entity action) {
    const entity picture = zox_get_link(world, get_input_action_player(world, action), ViewerLink);
    return zox_valid(picture) ? zox_get_link(world, picture, CameraLink) : 0;
}

// moves a camera that flies by seconds of its speed along its own axes
static void viewer_fly(ecs* world, entity camera, float3 along, float seconds) {
    if (!zox_valid(camera) || !zox_has(camera, FlySpeed)) {
        return;
    }
    const float3 move = float3_scale(along, seconds * zox_getv(camera, FlySpeed));
    zox_setm(camera, Position3D, float3_add(zox_getv(camera, Position3D),
        float4_rotate_float3(zox_getv(camera, Rotation3D), move)));
}

#define view_dolly_seconds 0.15f    // of its speed a notch
#define view_orbit_notch 1.15f      // times nearer a notch
#define view_orbit_range 6.0f       // times nearer or further than it opened

// a camera moved ahead by notches of the wheel: a flying one by its speed, one turning round a point by its distance to it
static void viewer_dolly(ecs* world, entity camera, float notches) {
    if (zox_valid(camera) && zox_has(camera, ViewOrbit)) {
        view_orbit orbit = zox_getv(camera, ViewOrbit);
        orbit.distance = clampf(orbit.distance * powf(view_orbit_notch, -notches), orbit.fitted / view_orbit_range, orbit.fitted * view_orbit_range);
        zox_setm(camera, ViewOrbit, orbit);
    } else {
        viewer_fly(world, camera, (float3) { 0, 0, -notches }, view_dolly_seconds);
    }
}

#define view_look_turn 0.003f       // radians a pixel
#define view_look_limit 1.55f       // up and down, short of straight
#define view_speed_notch 1.25f
#define view_speed_least 0.5f       // metres a second
#define view_speed_most 200.0f

static void viewer_turn(ecs* world, entity camera, int2 pixels) {
    if (!zox_valid(camera)) {
        return;
    }
    float3 euler = zox_getv(camera, Euler);
    euler.x = clampf(euler.x + pixels.y * view_look_turn, -view_look_limit, view_look_limit);
    euler.y -= pixels.x * view_look_turn;
    zox_setm(camera, Euler, euler);
}

static void viewer_quicken(ecs* world, entity camera, float notches) {
    if (zox_valid(camera) && zox_has(camera, ViewOrbit)) {
        viewer_dolly(world, camera, notches);
    } else if (zox_valid(camera) && zox_has(camera, FlySpeed)) {
        zox_setm(camera, FlySpeed, clampf(zox_getv(camera, FlySpeed) * powf(view_speed_notch, notches), view_speed_least, view_speed_most));
    }
}
