// A player's input to its character's move (doc/plans/movement.md): its move action's stick as the way it wants to go
//  (MoveDirection) and face (FaceDirection); the move (move.c) walks it by those, running or crouched (run.c, crouch.c)
//  - the stick through its camera: first person along the character's facing (the mouse turns it, rotation.c), third
//    person along the orbit camera's (fun/third_person.c), topdown and ortho along their camera's
//  - not playing, its movement off, a free camera: it wants nothing (it would walk on, on the last input)
//  - a headset walks without inertia, on its own (below)

// a headset: the stick moves the view at once at its top speed (xr_stick_velocity, body.c adds it to the view); the
//  body's move is that and a push toward the view's lead on it (xr_stick_lead), so it walks after the view and back
//  under it when it stops, by the move's physics (inertia, collisions, the speed stat)
//  - along the head's heading (xr_stick_ahead), not the body's: the body eases after the head, up to 20 degrees off
//    it, and walked a player looking out a doorway into its frame (a Quest play test, tst xr_door)
//  - at the body's speed that way: the stick turned into the body's frame, its sideways part at the side speed, its
//    forward part at the forward speed, so walking across the body's facing is slower (tst xr_stick_speed)
// the stick's walk (local: its way, x right, z ahead, as long as it's pushed) along the view, at the body's (frame)
//  speed that way: its side speed across it (top.x), its forward speed along it (top.y)
static inline float3 xr_stick_move(float4 frame, float4 view, float3 local, float2 top) {
    const float3 way = float4_rotate_float3(view, (float3) { local.x * top.x, 0, local.z * top.y });
    const float3 body = float4_rotate_float3(float4_inverse(frame), float4_rotate_float3(view, (float3) { local.x, 0, local.z }));
    const float speed = float3_length((float3) { body.x * top.x, 0, body.z * top.y });
    return float3_length(way) > 0 ? float3_scale(float3_normalize(way), speed) : float3_zero;
}

static inline void player3_move_xr(ecs* world, entity character, MoveDirection* move, float2 stick) {
    const float4 frame = zox_getv(character, Rotation3D);
    const float3 up = character_up(world, character);
    const float2 top = character3_top_speed(world, character);
    const float3 local = player3_move_local(stick);
    const float3 facing = physics3_flatten(float4_rotate_float3(frame, (float3) { 0, 0, is_camera_positive_z ? 1 : -1 }), up);
    const float4 view = float3_length(xr_stick_ahead) > 0 && float3_length(facing) > 0.1f ?
        quaternion_rotate(quaternion_from_to(float3_normalize(facing), xr_stick_ahead), frame) : frame;
    xr_stick_velocity = physics3_flatten(xr_stick_move(frame, view, local, top), up);
    const float3 wanted = float3_add(xr_stick_velocity, float3_scale(xr_stick_lead, xr_stick_catch));
    const float3 in_frame = float4_rotate_float3(float4_inverse(frame), wanted);
    move->value = float4_rotate_float3(frame, (float3) { top.x > 0 ? in_frame.x / top.x : 0, 0, top.y > 0 ? in_frame.z / top.y : 0 });
}

void player3d_move_system(iter* it) {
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
        if (!zox_valid(character) || !zox_has(character, Character3) || !zox_has(character, MoveDirection) ||
            zox_has(character, Behaviour)) {      // its ai says (dbg/autoroam.c, auto_player)
            continue;
        }
        // written in place, once a frame: two deferred sets in one pass lost the stick's (tst walk_bob stood still)
        MoveDirection* move = zox_getm(character, MoveDirection);
        move->value = float3_zero;      // wants nothing unless its input says (below)
        if (zox_xr_active) {
            xr_stick_velocity = float3_zero;
        }
        if (!player3_walks(world, player)) {
            continue;
        }
        // the action's x points left, its move's right
        const float2 left_stick = float2_add((float2) { -stick->value.x, stick->value.y }, player_script_stick);
        // a headset walks without inertia: the stick sets the ground velocity, at speed the frame it's pushed,
        //  stopped the frame it's let go (accelerating up and friction coasting down felt like lag, and sickens)
        if (player3_xr_walks(world, character)) {
            player3_move_xr(world, character, move, left_stick);
            continue;
        }
        // the frame the stick moves in: its camera's (and it turns to face that way), else its own facing
        const entity camera = zox_get_link(world, character, CameraLink);
        const byte camera_mode = player3_camera_mode(world, character);
        const byte camera_facing = camera_mode == zox_camera_state_topdown || camera_mode == zox_camera_state_ortho ||
            camera_mode == zox_camera_state_third_person;
        // the mouse turns it at once (rotation.c); a headset's body steers after its view (xr/fun/body.c sets it)
        //  - the mouse's facing is its aim: a knock's spin about its up is taken off (a knock tips it, its balance
        //      rights it), nothing would steer it back
        if (!camera_facing && !player_physics_turn && !zox_xr_active) {
            zox_setv(character, FaceDirection, float3_zero);
            if (zox_has(character, Omega3D)) {
                zox_getm(character, Omega3D)->value.y = 0;
            }
        }
        if (left_stick.x == 0 && left_stick.y == 0) {
            continue;
        }
        float4 frame = zox_getv(character, Rotation3D);
        if (camera_facing) {
            const float4 camera_rotation = zox_getv(camera, Rotation3D);
            if (camera_mode == zox_camera_state_third_person) {
                frame = third_person_move_rotation(camera_rotation);   // fun/third_person.c
            } else {
                float3 camera_euler = quaternion_to_euler(camera_rotation);
                camera_euler.x = 0;
                camera_euler.z = 0;
                frame = euler_to_quaternion(camera_euler);
            }
        }
        move->value = float4_rotate_float3(frame, player3_move_local(left_stick));
        if (camera_facing) {
            const byte travels = third_person_faces_travel && camera_mode == zox_camera_state_third_person;
            zox_setv(character, FaceDirection, travels ? move->value : float4_rotate_float3(frame, (float3) { 0, 0, is_camera_positive_z ? 1 : -1 }));
        }
    }
    zox_sys_on_end();
} zoxd_system(player3d_move_system);
