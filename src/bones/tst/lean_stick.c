// tst: lean_stick, a hand on what it leans on, whatever its length (LeanStick, bones/ik/sys/stick.c)
//  - the course's person (walk_body.c) with a right arm, on a short stick, then a longer one: standing the stick's foot is
//    on the ground, ahead of it and out to its right, the hand over it; walking it's lifted and put ahead again, never
//    through the ground, and stays put while it's down
//  - run: bash bsh/tst.sh lean_stick
#define zox_tst_stick_frames 240
static const float zox_tst_stick_long[] = { 0.4f, 0.48f };

static entity zox_tst_stick_arm(ecs* world, const zox_tst_loco_body* b) {
    const float3 chest = zox_getv(b->chest, BonePosition), shoulder = { -0.18f, chest.y + 0.12f, 0 };
    const float3 elbow = { shoulder.x, shoulder.y - 0.17f, 0 }, hand = { shoulder.x, elbow.y - 0.17f, 0 };
    const entity a = zox_tst_loco_bone(world, b->skeleton, b->chest, shoulder, chest);
    zox_add(a, ShoulderBone);
    zox_setv(a, IKTarget, float3_zero);
    zox_setv(a, IKWeight, 0);
    zox_set_link(world, b->skeleton, ShoulderBoneLink, a);
    const entity c = zox_tst_loco_bone(world, b->skeleton, a, elbow, shoulder);
    zox_add(c, ArmBone);
    const entity d = zox_tst_loco_bone(world, b->skeleton, c, hand, elbow);
    zox_add(d, HandBone);
    zox_set_link(world, b->skeleton, HandBoneLink, d);
    return a;
}

static void zox_tst_stick_run(ecs* world, entity shoulder, double dt) {
    zox_setv(shoulder, IKWeight, 0);        // (the swing's to say, each frame)
    zox_tst_loco_run(world, dt);
    const double delta = zox_delta_time;
    zox_delta_time = dt;
    zox_run(world, zox_id(stick_lean_system));
    zox_run(world, zox_id(arm_ik_system));
    zox_run(world, zox_id(root_place3_system));
    zox_delta_time = delta;
}

// where the stick's foot is: down the hand's fingers, over the ground (y 0 its soles)
static float3 zox_tst_stick_foot(ecs* world, const zox_tst_loco_body* b, float along) {
    const entity hand = zox_get_link(world, b->skeleton, HandBoneLink);
    const float3 end = float3_add(zox_getv(hand, Position3D), float4_rotate_float3(zox_getv(hand, Rotation3D), (float3) { 0, -along, 0 }));
    return (float3) { end.x, end.y + zox_getv(b->legs[0].foot, BoneSize).y, end.z };
}

static byte zox_tst_lean_stick_ready(ecs* world) {
    const double dt = 1.0 / 60;
    const int kind = 0;
    for (byte k = 0; k < 2; k++) {
        const float along = zox_tst_stick_long[k];
        zox_tst_loco_spawn(world, kind);
        const zox_tst_loco_body* b = &zox_tst_loco[kind];
        const entity shoulder = zox_tst_stick_arm(world, b);
        zox_set(b->skeleton, LeanStick, { { along, 0 } });
        zox_tst_loco_run(world, dt);
        bone_bodies_add(world, b->skeleton);
        for (int f = 0; f < zox_tst_loco_settle; f++) {
            zox_tst_stick_run(world, shoulder, dt);
        }
        const float3 stands = zox_tst_stick_foot(world, b, along), hand = zox_getv(zox_get_link(world, b->skeleton, HandBoneLink), Position3D);
        zox_log("[tst] lean_stick: [%.2f] long, its foot at [%.2f %.3f %.2f], the hand at [%.2f %.2f %.2f]", along,
            stands.x, stands.y, stands.z, hand.x, hand.y, hand.z);
        zox_tst_check(fabsf(stands.y) < 0.02f, "[%.2f] long its foot's [%.3f] off the ground", along, stands.y);
        zox_tst_check(stands.z > 0.05f && stands.x < -0.18f, "its foot's at [%.2f %.2f], not ahead and out to the right", stands.x, stands.z);
        zox_tst_check(hand.y > along * 0.85f, "the hand's at [%.2f], not over it", hand.y);
        zox_setv(b->owner, Velocity3D, ((float3) { 0, 0, 0.4f }));
        zox_setv(b->skeleton, WalkState, 1);
        float3 was = stands;
        float low = 9, high = 0;
        int down = 0, slid = 0;
        for (int f = 0; f < zox_tst_stick_frames; f++) {
            zox_tst_stick_run(world, shoulder, dt);
            const float3 now = zox_tst_stick_foot(world, b, along);
            low = fminf(low, now.y);
            high = fmaxf(high, now.y);
            if (f > 30 && now.y < 0.01f && was.y < 0.01f) {
                down++;
                slid += fabsf(now.z - was.z) > 0.4f * (float) dt * 0.5f;
            }
            was = now;
        }
        zox_log("[tst] lean_stick: walking its foot's from [%.3f] to [%.3f], down [%i] frames, slid [%i] of them", low, high, down, slid);
        zox_tst_check(low > -0.03f, "walking its foot's [%.3f] under the ground", low);
        zox_tst_check(high > 0.02f, "walking it's lifted [%.3f]", high);
        zox_tst_check(down > zox_tst_stick_frames / 5 && slid * 5 < down, "its foot slid [%i] of the [%i] frames it was down", slid, down);
        zox_tst_loco_end(world, &kind, 1);
    }
    return 1;
}

void zox_tsts_lean_stick(ecs* world) {
    zox_tst_add("lean_stick", zox_tst_lean_stick_ready, NULL, 30);
    zox_tst_set_setup("lean_stick", NULL, 1);
}
