// The orbit camera (third person): not a child of its target (CameraTarget), it orbits it
//  - the mouse (locked), a right-finger swipe or a right stick turns it round (ActionLook, orbit_look_input) (Euler: pitch x, yaw y, in radians), the wheel zooms (ActionZoom)
//  - it looks at the target's head height from its OrbitDistance away (orbit_distance to start), eased there (orbit_follow a second)
//  - after a manual look it holds that view, then lazily swings behind the direction its target runs, not one that
//    backs towards it: "back" is the camera's, it would turn with it, round and round
//  - on a poly terrain (its target's TerrainLink) it stays over the ground
//  - the character walks along its facing (movement.c), not turned by the mouse (rotation.c)
float orbit_distance_min = 2;
float orbit_distance_max = 20;
float orbit_pitch_min = -0.3f;      // radians: under the target a little
float orbit_pitch_max = 1.3f;       // nearly overhead
float orbit_follow = 12;            // how fast it eases to where it should be (a second)
float orbit_auto_delay = 1.2f;      // a manual look holds its view this long before follow-behind resumes
float orbit_auto_follow = 2.5f;     // how fast it swings behind a running target (a second)
float orbit_auto_speed = 0.2f;      // target speed that starts follow-behind
float orbit_mouse = 0.004f;
float orbit_stick = 2.5f;           // radians a second at full stick
float orbit_wheel = 0.8f;           // metres a wheel step

// a look's turn of the orbit camera: x yaw, y pitch (up raises it over its target), from a mouse's delta (y up) or
//  a stick's push (x is left, y up) this frame
//  - mouse: right turns it right, up lowers it (it looks up, as first person)
//  - stick: left turns it left, up lowers it: up looks up, by a stick as by the mouse, third person as first
static inline float2 orbit_look_input(float2 mouse_delta, float2 stick, float dt) {
    return (float2) {
        -mouse_delta.x * orbit_mouse + stick.x * orbit_stick * dt,
        -mouse_delta.y * orbit_mouse - stick.y * orbit_stick * dt };
}

static inline float orbit_follow_yaw(float yaw, float3 velocity, float amount) {
    velocity.y = 0;
    if (float3_length(velocity) < orbit_auto_speed) {
        return yaw;
    }
    const float wanted = atan2f(-velocity.x, -velocity.z);
    const float delta = atan2f(sinf(wanted - yaw), cosf(wanted - yaw));
    // all of it from ahead to straight sideways, fading to none at 30 degrees back
    const float weight = clampf(1 + 2 * cosf(delta), 0, 1);
    return yaw + delta * amount * weight;
}

// a player's look at its orbit camera: a finger grabs the view, dragged up the camera goes up, a mouse's looks up
static inline float2 orbit_look(ecs* world, entity player, int2 delta, float2 stick) {
    float2 pixels = int2_to_float2(delta);
    if (zox_getv(player, DeviceMode) == zox_device_mode_touchscreen) {
        pixels.y = -pixels.y;
    }
    return orbit_look_input(pixels, stick, (float) zox_delta_time);
}

// a player's camera while it orbits, else 0
static entity orbit_camera_of(ecs* world, entity player) {
    const entity camera = zox_get_link(world, player, CameraLink);
    return zox_getv(player, PlayerState) == zox_player_state_playing && zox_valid(camera) && zox_has(camera, OrbitDistance) &&
        zox_getv(camera, CameraState) == zox_camera_state_third_person ? camera : 0;
}

// the lowest a camera may be over a poly terrain at a point (world space), or -infinity off it
static inline float orbit_ground(ecs* world, entity target, float3 point) {
    const entity terrain = zox_get_link(world, target, TerrainLink);
    if (!zox_valid(terrain) || !zox_has(terrain, PolyTerrain)) {
        return -INFINITY;
    }
    const PolyHeights* heights = zox_get(terrain, PolyHeights);
    const float3 local = float3_sub(point, zox_getv(terrain, Position3D));
    return collider_height_at(heights->value, zox_getv(terrain, PolyCells), zox_getv(terrain, Size2), local.x, local.z) + 0.4f;
}

// a player's zoom brings its orbit camera closer or further, before it's placed
void orbit_zoom_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceStick);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZeviceStick, zoom);
        const entity camera = orbit_camera_of(world, get_input_action_player(world, e));
        if (camera) {
            const float distance = zox_getv(camera, OrbitDistance) - zoom->value.y * orbit_wheel;
            zox_setm(camera, OrbitDistance, clampf(distance, orbit_distance_min, orbit_distance_max));
        }
    }
    zox_sys_on_end();
} zoxd_system(orbit_zoom_system);

void orbit_camera_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceStick);
    zox_sys_in(ZevicePointerDelta);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZeviceStick, stick);
        zox_sys_i(ZevicePointerDelta, delta);
        const entity player = get_input_action_player(world, e);
        const entity camera = orbit_camera_of(world, player);
        const entity target = camera ? zox_get_link(world, camera, CameraTarget) : 0;
        if (!zox_valid(target)) {
            continue;
        }
        const float2 input = orbit_look(world, player, delta->value, stick->value);
        float idle = zox_has(camera, OrbitIdle) ? zox_getv(camera, OrbitIdle) : orbit_auto_delay;
        if (input.x != 0 || input.y != 0) {
            idle = 0;
        } else {
            idle += zox_delta_time;
        }
        float3 euler = zox_getv(camera, Euler);
        euler.y += input.x;
        euler.x = clampf(euler.x + input.y, orbit_pitch_min, orbit_pitch_max);
        if (idle >= orbit_auto_delay && zox_has(target, Velocity3D)) {
            const float amount = fminf(1, orbit_auto_follow * zox_delta_time);
            euler.y = orbit_follow_yaw(euler.y, zox_getv(target, Velocity3D), amount);
        }
        const float3 look = orbit_look_point(zox_getv(target, Position3D));
        float3 wanted = orbit_position(look, euler, zox_getv(camera, OrbitDistance));
        wanted.y = fmaxf(wanted.y, orbit_ground(world, target, wanted));
        const float ease = fminf(1, orbit_follow * zox_delta_time);
        const float3 position = float3_lerp(zox_getv(camera, Position3D), wanted, ease);
        zox_setv(camera, OrbitIdle, idle);
        zox_setv(camera, Euler, euler);
        zox_setv(camera, Position3D, position);
        zox_setv(camera, Rotation3D, camera_look_at(position, look));
    }
    zox_sys_on_end();
} zoxd_system(orbit_camera_system);
