// a player's look turns its character, in first person: by pixels (a mouse, a swipe), else by a stick's push
void player3_rotate_system(iter* it) {
    zox_sys_on_begin();
    const float2 stick_turn = { 0.04f, 0.03f };     // radians a frame at full stick
    const float mouse_turn = 0.0032f;               // radians a pixel
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceStick);
    zox_sys_in(ZevicePointerDelta);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZeviceStick, stick);
        zox_sys_i(ZevicePointerDelta, delta);
        const entity player = get_input_action_player(world, e);
        const entity character = player3_plays(world, player);
        if (!character || zox_has(character, DisableMovement)) {
            continue;
        }
        // third person's orbit camera turns by the look itself (orbit.c), the character faces where it walks
        const entity camera = zox_get_link(world, player, CameraLink);
        if (zox_valid(camera) && zox_getv(camera, CameraState) != zox_camera_state_first_person) {
            continue;
        }
        float2 euler = { delta->value.y * mouse_turn, -delta->value.x * mouse_turn };
        if (!euler.x && !euler.y) {
            euler = (float2) { stick->value.y * stick_turn.y, stick->value.x * stick_turn.x };
        }
        euler.y += player_script_turn;
        // a headset looks up and down itself (xr/fun/body.c turns the head), a stick's pitch would fight it
        if (zox_xr_active) {
            euler.x = 0;
        }
        if (!euler.x && !euler.y) {
            continue;
        }
        if (player_physics_turn && !zox_xr_active && euler.y) {
            // the way it wants to face turned, from its facing if it wants none; the move turns it after (move.c)
            float3 face = zox_getv(character, FaceDirection);
            if (!face.x && !face.z) {
                face = float4_rotate_float3(zox_getv(character, Rotation3D), (float3) { 0, 0, 1 });
            }
            face = float4_rotate_float3(quaternion_from_axis_angle(float3_up, euler.y), face);
            zox_setv(character, FaceDirection, face);
            euler.y = 0;
        }
        if (zox_xr_active) {
            xr_stick_turn += euler.y;   // a headset's view turns (xr/fun/body.c), the body steers after it
            continue;
        }
        Rotation3D* character_rotation = zox_getm(character, Rotation3D);
        // turned about its own up (on a ceiling or a wall too: its balance stands it on its gravity, balance3_system)
        character_rotation->value = float4_normalize(quaternion_rotate(character_rotation->value,
            quaternion_from_axis_angle(float3_up, euler.y)));
        // Set Rotation
        entity skeleton = get_skeleton(world, character);
        entity head_bone = zox_valid(skeleton) ?
            zox_get_link(world, skeleton, HeadBoneLink) :
            0;
        if (!zox_valid(head_bone)) {
            continue;
        }
        head_bone = zox_get_child_by_id(world, head_bone, zox_id(Camera));
        if (!zox_valid(head_bone)) {
            continue;
        }
        LocalRotation3D* head_rotation = zox_getm(head_bone, LocalRotation3D);
        // NOTE: Positive for headbone, negative for camera
        head_rotation->value = camera_pitch_add(head_rotation->value, euler.x, 89 * degrees_to_radians);
    }
    zox_sys_on_end();
} zoxd_system(player3_rotate_system);
