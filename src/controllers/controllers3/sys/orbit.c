// The orbit camera (third person): not a child of its target (CameraTarget), it orbits it
//  - the mouse (locked), a right-finger swipe or a right stick turns it round (ActionLook, orbit_look_input) (Euler: pitch x, yaw y, in radians), the wheel zooms (ActionZoom)
//  - a look is at once: its place is its turn round what it looks at (focus). What's eased is the focus: over the target's
//    head, a little ahead of it the way it goes, and a jump goes up in its view without it (orbit_rise, orbit_fall)
//  - after a manual look it holds that view, then lazily swings behind the way its target means to go, no faster than
//    orbit_auto_most and never at once. Not one that backs towards it: "back" is the camera's, it would turn with it, round
//    and round. Nor by what shoves it: slid aside by a boulder, the camera turned and "ahead" with it (tst zeland_walk, seed 1)
//  - further off a fast target (orbit_stretch), looking down more the way downhill, less uphill (orbit_tilt)
//  - on a poly terrain (its target's TerrainLink) it rises over the land between them; what stands between them brings it
//    closer (fun/orbit_free.c)
//  - the character walks along its facing (movement.c), not turned by the mouse (rotation.c)
#define orbit_jumped 3.0f           // metres in a frame past its speed's: its target was put there
#define orbit_nearest 1.8f          // metres off, whatever's in the way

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

// a point eased after one that went steadily from where it was to where it is this frame: the same at any frame rate
static inline float orbit_eased(float at, float was, float now, float rate, float dt) {
    if (dt <= 0) {
        return at;
    }
    const float behind = (now - was) / dt / rate;
    return now - behind + (at - was + behind) * expf(-rate * dt);
}

// what it looks at this frame
static void orbit_focus_step(ecs* world, entity target, orbit_view* view, float3 velocity, float dt) {
    const float3 look = orbit_look_point(zox_getv(target, Position3D));
    if (!view->known || float3_distance(look, view->look) > orbit_jumped + float3_length(velocity) * dt * 2) {
        view->look = view->focus = look;    // its first, or its target was put somewhere else
        view->ahead = float3_zero;
    }
    const float3 before = view->ahead;
    float3 ahead = { velocity.x * orbit_ahead, 0, velocity.z * orbit_ahead };
    const float length = float3_length(ahead);
    ahead = length > orbit_ahead_most ? float3_scale(ahead, orbit_ahead_most / length) : ahead;
    view->ahead = float3_lerp(before, ahead, 1 - expf(-orbit_ahead_rate * dt));
    const float3 was = float3_add(view->look, before), now = float3_add(look, view->ahead);
    view->focus.x = orbit_eased(view->focus.x, was.x, now.x, orbit_follow, dt);
    view->focus.z = orbit_eased(view->focus.z, was.z, now.z, orbit_follow, dt);
    const byte flies = zox_has(target, Grounded) && zox_getv(target, Grounded) != ground_state_grounded;
    if (flies) {
        const float held = clampf(view->focus.y, look.y - orbit_rise, look.y + orbit_fall);
        view->focus.y += (held - view->focus.y) * (1 - expf(-orbit_follow * dt));
    } else {
        view->focus.y = orbit_eased(view->focus.y, view->look.y, look.y, orbit_follow_up, dt);
    }
    view->look = look;
}

// how fast its target goes the way it means to: not what it's shoved by
static float3 orbit_travel(ecs* world, entity target, float3 velocity) {
    velocity.y = 0;
    if (!zox_has(target, MoveDirection)) {
        return velocity;
    }
    const float3 move = zox_getv(target, MoveDirection);
    const float length = float3_length(move);
    return length > 0.01f ? float3_scale(move, fmaxf(0, float3_dot(velocity, move)) / (length * length)) : float3_zero;
}

// its place this frame; follows: its last manual look is long enough ago to turn by itself
static float3 orbit_step(ecs* world, entity camera, entity target, const orbit_ground* ground, orbit_view* view, float3* euler,
    byte looks, byte follows, float dt) {
    const float3 velocity = zox_has(target, Velocity3D) ? zox_getv(target, Velocity3D) : float3_zero;
    const float3 travel = orbit_travel(world, target, velocity);
    const float speed = float3_length(travel);
    orbit_focus_step(world, target, view, velocity, dt);
    // behind it
    const float off = follows ? orbit_follow_yaw(euler->y, travel, 1) - euler->y : 0;
    const float spin = clampf(off * orbit_auto_follow, -orbit_auto_most, orbit_auto_most);
    view->spin = looks ? 0 : float_lerp(view->spin, spin, 1 - expf(-orbit_auto_ease * dt));
    euler->y += view->spin * dt;
    // further off, and tilted to its way
    const float eases = 1 - expf(-orbit_ease * dt);
    view->stretch = float_lerp(view->stretch, orbit_stretch * clampf(speed / orbit_stretch_speed, 0, 1), eases);
    if (follows && speed > orbit_auto_speed) {
        const float rises = orbit_ground_rise(ground, zox_getv(target, Position3D), float3_scale(travel, 1 / speed));
        const float along = -(travel.x * sinf(euler->y) + travel.z * cosf(euler->y)) / speed;
        view->tilts = float_lerp(view->tilts, clampf(-rises * along * orbit_tilt, -orbit_tilt, orbit_tilt), 1 - expf(-orbit_tilt_ease * dt));
    }
    view->tilt = float_lerp(view->tilt, view->tilts, 1 - expf(-orbit_tilt_ease * dt));
    const float wanted = zox_getv(camera, OrbitDistance) * (1 + view->stretch);
    if (!view->known) {
        view->reach = fminf(wanted, float3_distance(zox_getv(camera, Position3D), view->focus));
        view->known = 1;
    }
    // over the land behind it, up quickly and back slowly
    const float pitch = clampf(euler->x + view->tilt, orbit_pitch_min, orbit_pitch_max);
    const float lift = clampf(orbit_ground_pitch(ground, view->focus, euler->y, wanted, orbit_clear) - pitch, 0, orbit_pitch_max - pitch);
    const float lifts = 1 - expf(-(lift > view->lift ? orbit_follow : orbit_ease) * dt);
    view->lifts = float_lerp(view->lifts, lift, lifts);
    view->lift = float_lerp(view->lift, view->lifts, lifts);
    const float3 turned = { pitch + view->lift, euler->y, 0 };
    // in front of what's in the way
    const float open = orbit_free(world, target, ground, view->focus, orbit_position(view->focus, turned, wanted));
    const float reach = fmaxf(fminf(wanted, open), orbit_nearest);
    const float rate = open < view->reach ? orbit_blocked_rate : orbit_zoom_rate * (open < wanted ? 0.25f : 1);
    view->reach = float_lerp(view->reach, reach, 1 - expf(-rate * dt));
    float3 position = orbit_position(view->focus, turned, view->reach);
    position.y = fmaxf(position.y, orbit_ground_height(ground, position) + orbit_clear * 0.5f);
    return position;
}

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
        if (!zox_has(camera, OrbitView)) {
            zox_set(camera, OrbitView, { 0 });
            continue;
        }
        const float dt = (float) zox_delta_time;
        const float2 input = orbit_look(world, player, delta->value, stick->value);
        const byte looks = input.x != 0 || input.y != 0;
        const float idle = looks ? 0 : (zox_has(camera, OrbitIdle) ? zox_getv(camera, OrbitIdle) : orbit_auto_delay) + dt;
        orbit_view* view = &zox_getm(camera, OrbitView)->value;
        float3 euler = zox_getv(camera, Euler);
        euler.y += input.x;
        euler.x = clampf(euler.x + input.y, orbit_pitch_min, orbit_pitch_max);
        const orbit_ground ground = orbit_ground_get(world, target);
        const float3 position = orbit_step(world, camera, target, &ground, view, &euler, looks, idle >= orbit_auto_delay, dt);
        zox_setv(camera, OrbitIdle, idle);
        zox_setv(camera, Euler, euler);
        zox_setv(camera, Position3D, position);
        zox_setv(camera, Rotation3D, camera_look_at(position, view->focus));
    }
    zox_sys_on_end();
} zoxd_system(orbit_camera_system);
