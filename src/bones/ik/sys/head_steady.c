// A head kept level and on what it looks at as its body moves under it (not a first person one, its camera aims it:
//  head_look.c; nor a headset's, HeadHeld)
//  - level: it turns by its body's heading, not its body's tilt (a knock's), its chest's lean (running, speeding up, tipped off
//    balance) or its twist (a punch's): its neck takes them off the same frame they come, by head_level_share. A body lying
//    down lets it go (its head's on its pillow)
//  - its look (HeadLook) is on top: LookTarget's or a place's (head_place_point), eased. With one to look at it's held in the
//    world while it eases, so its body turning or stepping never takes it off it; with none it goes with its body, turned as it
//    looks around (LookAround)
//  - a livelier one is a little loose on its neck (set/_.c): its body's turn leaves it behind a moment (head_trail), and it goes
//    along with some of its body's lean (head_loll), as late
//  - its neck's reach is its joint's (muscles/sys/bodies.c); behind it (head_look_reach) it looks ahead
//  - last in zoxp_follow: after physics moved its body and the spine's writers leaned and turned its chest
#define head_level_share 0.92f

void head_steady_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    const float blend = float_min(1, zox_delta_time * head_look_speed);
    zox_sys_begin();
    zox_sys_in(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        const entity skeleton = zox_get_link(world, e, SkeletonLink);
        if (!zox_valid(skeleton) || zox_has(skeleton, LookLean) || zox_has(skeleton, Limp)) {
            continue;
        }
        const entity owner = zox_get_parent(world, skeleton);
        const skeleton_now now = skeleton_now_get(world, skeleton);
        float3 chest_point;
        float4 chest;
        skeleton_now_bone(world, &now, skeleton, zox_get_parent(world, e), &chest_point, &chest);
        const float3 up = zox_valid(owner) && zox_has(owner, Gravity3D) ? physics3_up(zox_getv(owner, Gravity3D)) : float3_up;
        const float3 body_up = float4_rotate_float3(now.now_rotation, float3_up);
        const float upright = float3_dot(body_up, up);
        // (getting up it looks where it will)
        const byte rises = body_rises(world, skeleton);
        const float share = head_level_share * (rises ? 1 : float_smoothstep((upright - 0.3f) / 0.4f));
        const float4 level = share > 0 ? quaternion_rotate(quaternion_from_to(body_up, up), now.now_rotation) : chest;
        const float4 stand = share > 0 ? quaternion_normalize2(quaternion_slerp(chest, level, share)) : chest;
        HeadLook* looks = zox_getm(skeleton, HeadLook);
        const float2 around = zox_getv(skeleton, LookAround);
        float4 look = look_around_rotation(around);
        float4 own = looks->value;
        float3 point;
        float turned = 1;
        const entity target = zox_getv(skeleton, LookTarget);
        byte has_point = zox_valid(target);
        if (has_point) {
            point = look_point(world, target);
        } else if (head_place_point(world, e, skeleton, &point)) {
            has_point = 1;
            turned = head_place_nudge;
        }
        const float4 stand_inverse = quaternion_inverse(stand);
        if (has_point) {
            // (camera_look_at turns -z to a point: given it mirrored, its face, +z, turns to it)
            const float3 from = skeleton_now_point(&now, position->value);
            const float4 there = quaternion_rotate(stand_inverse, camera_look_at(from, float3_sub(float3_scale(from, 2), point)));
            if (float4_rotate_float3(there, float3_forward).z > head_look_reach) {
                look = quaternion_slerp(quaternion_identity, there, turned);
                // held where it was asked to look: from where it is yet, it was eased twice over
                own = quaternion_rotate(stand_inverse, bone_asked_rotation(world, e, skeleton));
            }
        }
        if (!has_point && (head_trail > 0 || head_loll > 0)) {
            head_loose(world, skeleton, &now, body_up, &own, &look);
        }
        looks->value = quaternion_normalize2(quaternion_slerp(own, look, blend));
        bone_pose_set(world, e, quaternion_normalize2(quaternion_rotate(quaternion_inverse(chest), quaternion_rotate(stand, looks->value))));
    }
    zox_sys_on_end();
} zoxd_system(head_steady_system);
