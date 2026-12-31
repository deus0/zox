// tst: body_loose, a body's follow-through: limbs loose on their joints (muscles/fun/loose.c), its waddle, bow and weight shift (set/_.c)
//  - walk_body.c's bare bodies with an arm each, no game: a person, one with short limbs, one with long
//  - stands 7 seconds, sets off, walks, stops, spins half round, hops and lands; the same at 60, 30 and 15 frames a second
//  - its arm's left behind as it sets off, swings on past as it stops, then hangs still; a long arm slower than a short one
//  - its head goes on a little after it spins; landing bows it; walking it's over each foot in turn; standing it shifts its weight, its feet still
//  - an arm the ik has (its hand on something) is on it, not loose; one with a weight in its hand swings slower
//  - looking at something as it walks, its head's on it; its chest never snaps from one way of moving to another
//  - a foot on higher ground its hips tilt with it, both feet on theirs
//  - run: bash bsh/tst.sh body_loose
#define zox_tst_bl_kinds 3
#define zox_tst_bl_rates 3
// seconds into a part of its course
#define zox_tst_bl_off 0.5f         // setting off
#define zox_tst_bl_turn 0.3f        // half round
#define zox_tst_bl_on 0.6f          // stopped, its arm's swung on by now
#define zox_tst_bl_back 1.2f        // and back
#define zox_tst_bl_longest 3.0f
static const zox_tst_loco_kind zox_tst_bl_bodies[zox_tst_bl_kinds] = {
    { "person", 0.21f, 0.20f, 2, 0 },
    { "short", 0.11f, 0.11f, 2, 0 },
    { "long", 0.36f, 0.30f, 2, 0 },
};
static const double zox_tst_bl_dts[zox_tst_bl_rates] = { 1.0 / 60, 1.0 / 30, 1.0 / 15 };
enum { zox_tst_bl_stand, zox_tst_bl_walk, zox_tst_bl_stop, zox_tst_bl_spin, zox_tst_bl_hop, zox_tst_bl_land, zox_tst_bl_held, zox_tst_bl_look, zox_tst_bl_carry, zox_tst_bl_slope, zox_tst_bl_parts };
static const float zox_tst_bl_seconds[zox_tst_bl_parts] = { 7, 1.6f, 2, 1, 0.8f, 1.6f, 1, 2.5f, 1.6f, 1.5f };

typedef struct {
    float behind;           // radians its arm's left behind, setting off
    float on, past;         // swung on as it stops, then back past where it hangs
    float again;            // seconds from the one to the other
    float left;             // still off, two seconds after
    float head;             // its head's, spun round
    float bow;              // its lean ahead, landed
    float bow_left;
    float waddle[2];        // over each side, walking
    float shift[2];         // its hips to each side of its feet, of its leg, standing
    float drift;            // the most a foot moved in a frame then, metres
    float held;             // an arm the ik has
    float looks;            // degrees off what it looks at, the most
    float tilt;             // its hips', a foot on higher ground, radians
    float off;              // its feet off that ground, of its leg
    float snap;             // radians a second its chest is turned at the most
} zox_tst_bl_measure;
static float zox_tst_bl_swings[3];      // seconds: empty, loaded, twice as long
static zox_tst_bl_measure zox_tst_bl[zox_tst_bl_rates][zox_tst_bl_kinds];

static entity zox_tst_bl_part(ecs* world, const zox_tst_loco_body* b, entity parent, float3 at, float3 from, float3 middle) {
    const entity e = zox_tst_loco_bone(world, b->skeleton, parent, at, from);
    zox_setv(e, BoneCentre, middle);
    return e;
}

static entity zox_tst_bl_arm(ecs* world, const zox_tst_loco_body* b, const zox_tst_loco_kind* kind) {
    const float leg = kind->upper + kind->lower, half = leg * 0.4f;
    const float3 chest = { 0, leg + 0.2f, 0 }, top = { -0.15f, leg + 0.3f, 0 }, elbow = { -0.15f, top.y - half, 0 };
    const entity arm = zox_tst_bl_part(world, b, b->chest, top, chest, (float3) { top.x, top.y - half / 2, 0 });
    zox_add(arm, ShoulderBone);
    zox_setv(arm, SwingState, 1);
    zox_setv(arm, SwingAngle, 28);
    zox_setv(arm, IKWeight, 0);
    zox_tst_bl_part(world, b, arm, elbow, top, (float3) { top.x, elbow.y - half / 2, 0 });
    const entity head = zox_get_link(world, b->skeleton, HeadBoneLink);
    const float3 neck = zox_getv(head, BonePosition);
    zox_setv(head, BoneCentre, ((float3) { 0, neck.y + 0.12f, 0.03f }));
    return arm;
}

static void zox_tst_bl_run(ecs* world, int rate, int i) {
    const float dt = zox_tst_bl_dts[rate];
    zox_tst_bl_measure* m = &zox_tst_bl[rate][i];
    zox_tst_loco_spawn(world, i);
    const zox_tst_loco_body* b = &zox_tst_loco[i];
    const entity arm = zox_tst_bl_arm(world, b, &zox_tst_bl_bodies[i]), head = zox_get_link(world, b->skeleton, HeadBoneLink);
    const float leg = zox_tst_bl_bodies[i].upper + zox_tst_bl_bodies[i].lower;
    zox_tst_loco_run(world, dt);
    bone_bodies_add(world, b->skeleton);
    for (int f = 0; f < zox_tst_loco_settle; f++) {
        zox_tst_loco_run(world, dt);
    }
    float speed = 0, yaw = 0;
    float4 chest = bone_pose(world, b->chest);
    const entity sight = zox_new();
    const entity hand = zox_get_child_by_id(world, arm, zox_id(Bone));
    for (int part = 0; part < zox_tst_bl_parts; part++) {
        if (part == zox_tst_bl_held) {
            zox_setv(arm, IKWeight, 1);
        } else if (part == zox_tst_bl_look) {
            zox_setv(arm, IKWeight, 0);
            const float3 at = zox_getv(b->owner, Position3D);
            zox_setv(sight, Position3D, float3_add(at, float4_rotate_float3(quaternion_from_euler((float3) { 0, yaw, 0 }), (float3) { 4, leg + 0.4f, 12 })));
            zox_setv(b->skeleton, LookTarget, sight);
        } else if (part == zox_tst_bl_carry) {
            zox_setv(b->skeleton, LookTarget, 0);
            zox_setv(hand, HandLoad, 2);
            zox_set_link(world, b->skeleton, HandBoneLink, hand);
        } else if (part == zox_tst_bl_slope) {
            for (int k = 0; k < 2; k++) {
                zox_setv(b->legs[k].thigh, FootLift, zox_getv(b->legs[k].thigh, BonePosition).x > 0 ? leg * 0.12f : 0);
            }
        }
        float on_at = 0;
        float3 feet[2] = { zox_getv(b->legs[0].foot, Position3D), zox_getv(b->legs[1].foot, Position3D) };
        const int frames = (int) (zox_tst_bl_seconds[part] / dt + 0.5f);
        for (int f = 0; f < frames; f++) {
            const float t = (f + 0.5f) * dt;
            const byte walks = part == zox_tst_bl_walk || part == zox_tst_bl_look || (part >= zox_tst_bl_held && part < zox_tst_bl_slope && t < zox_tst_bl_off), hops = part == zox_tst_bl_hop;
            speed += ((walks ? 2.0f : 0) - speed) * (1 - expf(-14 * dt));
            speed = !walks && speed < 0.02f ? 0 : speed;
            yaw += part == zox_tst_bl_spin && t < zox_tst_bl_turn ? (float) M_PI / zox_tst_bl_turn * dt : 0;
            const float4 rotation = quaternion_from_euler((float3) { 0, yaw, 0 });
            float3 velocity = float4_rotate_float3(rotation, (float3) { 0, 0, speed });
            velocity.y = hops ? 4.5f * (1 - t / 0.4f) : 0;
            zox_setv(b->owner, Rotation3D, rotation);
            zox_setv(b->owner, Velocity3D, velocity);
            zox_setv(b->owner, Grounded, hops ? 0 : ground_state_grounded);
            zox_setv(b->skeleton, WalkState, speed > 0.15f);
            zox_tst_loco_run(world, dt);
            const joint_drive* drive = &zox_get(arm, JointDrive)->value;
            const float off = drive->loose.x;       // (over 0 its end's behind)
            const float much = float3_length(drive->loose);
            const float3 lean = float4_rotate_float3(quaternion_inverse(rotation), zox_getv(b->skeleton, MotionLean));
            const float roll = -float4_rotate_float3(bone_pose(world, b->chest), float3_up).x;
            const float side = (zox_getv(b->hips, Position3D).x - zox_getv(b->owner, Position3D).x) / leg;
            const float4 chest_now = bone_pose(world, b->chest);
            m->snap = fmaxf(m->snap, float3_length(physics3_rotation_turn(quaternion_rotate(quaternion_inverse(chest), chest_now))) / dt);
            chest = chest_now;
            if (part == zox_tst_bl_look && t > 1) {
                const float3 way = float3_normalize(float3_sub(zox_getv(sight, Position3D), zox_getv(head, Position3D)));
                m->looks = fmaxf(m->looks, acosf(fminf(1, float3_dot(way, float4_rotate_float3(zox_getv(head, Rotation3D), float3_forward)))) * radians_to_degrees);
            }
            if (part == zox_tst_bl_slope && f == frames - 1) {
                m->tilt = float4_rotate_float3(quaternion_rotate(quaternion_inverse(rotation), zox_getv(b->hips, Rotation3D)), (float3) { 1, 0, 0 }).y;
                for (int k = 0; k < 2; k++) {
                    m->off = fmaxf(m->off, fabsf(zox_getv(b->legs[k].foot, Position3D).y - zox_getv(b->owner, Position3D).y - zox_getv(b->legs[k].thigh, FootLift)) / leg);
                }
            }
            if (part == zox_tst_bl_carry) {
                m->left = fmaxf(m->left, t > 1.5f ? much : 0);
            }
            switch (part) {
                case zox_tst_bl_stand:
                    m->shift[0] = fmaxf(m->shift[0], side);
                    m->shift[1] = fmaxf(m->shift[1], -side);
                    for (int k = 0; k < 2; k++) {
                        const float3 foot = zox_getv(b->legs[k].foot, Position3D);
                        m->drift = fmaxf(m->drift, float3_distance(foot, feet[k]));
                        feet[k] = foot;
                    }
                    break;
                case zox_tst_bl_walk:
                    m->behind = t < zox_tst_bl_off ? fmaxf(m->behind, off) : m->behind;
                    m->waddle[0] = fmaxf(m->waddle[0], roll);
                    m->waddle[1] = fmaxf(m->waddle[1], -roll);
                    break;
                case zox_tst_bl_stop:
                    if (-off > m->on && t < zox_tst_bl_on) {
                        m->on = -off;
                        m->past = 0;
                        on_at = t;
                    } else if (off > m->past && t < zox_tst_bl_back) {
                        m->past = off;
                        m->again = t - on_at;
                    }
                    m->left = much;
                    break;
                case zox_tst_bl_spin:
                    m->head = fmaxf(m->head, float3_length(zox_get(head, JointDrive)->value.loose));
                    break;
                case zox_tst_bl_land:
                    m->bow = fmaxf(m->bow, lean.z);
                    m->bow_left = fabsf(lean.z);
                    break;
                case zox_tst_bl_held:
                    m->held = fmaxf(m->held, much);
                    break;
            }
        }
    }
    zox_delete(b->owner);
    zox_delete(sight);
}

// seconds a stopped arm hanging down (its kg, how far out its hand is) takes to swing out and back, a weight in its hand
static float zox_tst_bl_swing(float mass, float out, float load) {
    const float3 moment = { 0, -(mass * out / 2 + load * out), 0 };
    const float inertia = mass * out * out / 3 + load * out * out, dt = 1 / 240.0f;
    joint_drive drive = { .pose = quaternion_identity, .went = { 0, 0, 1 } };
    for (float t = dt; t < zox_tst_bl_longest; t += dt) {
        muscle_loose(&drive, moment, inertia, quaternion_identity, float3_zero, float3_zero, 0.35f, 9.8f, dt);
        if (drive.loose.x > 0) {
            return t;
        }
    }
    return 0;
}

static byte zox_tst_body_loose_ready(ecs* world) {
    if (!prefab_bone) {
        return 0;
    }
    float* sets[] = { &limb_loose, &walk_waddle, &walk_twist, &walk_dip_bow, &idle_shift, &idle_breathe, &motion_lean_spring, &limb_loose_hold, &head_loose_share, &walk_hips_turn, &walk_hips_drop, &hips_ground };
    const float values[] = { 0.35f, 0.1f, 0.2f, 0.3f, 0.09f, 0.05f, 14, 4, 0.5f, 0.2f, 0.08f, 0.6f };
    float was[12];
    for (int k = 0; k < 12; k++) {
        was[k] = *sets[k];
        *sets[k] = values[k];
    }
    zox_tst_loco_kinds_set(zox_tst_bl_bodies);
    memset(zox_tst_bl, 0, sizeof(zox_tst_bl));
    for (int rate = 0; rate < zox_tst_bl_rates; rate++) {
        for (int i = 0; i < zox_tst_bl_kinds; i++) {
            zox_tst_bl_run(world, rate, i);
        }
    }
    zox_tst_bl_swings[0] = zox_tst_bl_swing(0.5f, 0.3f, 0);
    zox_tst_bl_swings[1] = zox_tst_bl_swing(0.5f, 0.3f, 2);
    zox_tst_bl_swings[2] = zox_tst_bl_swing(1, 0.6f, 0);
    zox_tst_loco_kinds_set(NULL);
    for (int k = 0; k < 12; k++) {
        *sets[k] = was[k];
    }
    return 1;
}

static void zox_tst_body_loose_check(ecs* world) {
    const float empty = zox_tst_bl_swings[0], loaded = zox_tst_bl_swings[1], longer = zox_tst_bl_swings[2];
    zox_log("[tst] [metric] body_loose an arm swings in [%.2f]s, with a weight [%.2f], twice as long [%.2f]", empty, loaded, longer);
    zox_tst_check(empty > 0 && loaded > empty * 1.15f, "loaded an arm swings in [%.2f]s, empty [%.2f]", loaded, empty);
    zox_tst_check(longer > empty * 1.3f, "twice as long an arm swings in [%.2f]s, [%.2f]", longer, empty);
    for (int rate = 0; rate < zox_tst_bl_rates; rate++) {
        for (int i = 0; i < zox_tst_bl_kinds; i++) {
            const zox_tst_bl_measure* m = &zox_tst_bl[rate][i];
            const zox_tst_bl_measure* fine = &zox_tst_bl[0][i];
            const char* name = zox_tst_bl_bodies[i].name;
            const int fps = (int) (1 / zox_tst_bl_dts[rate] + 0.5);
            zox_log("[tst] [metric] body_loose [%s] at [%i]: arm behind [%.2f], on [%.2f], back past [%.2f] in [%.2f]s, left [%.3f]; head [%.2f]; bow [%.2f] left [%.2f]; "
                "waddle [%.2f] [%.2f]; shift [%.2f] [%.2f], feet [%.4f]; held [%.3f]; off what it looks at [%.1f]; hips tilt [%.2f], feet off [%.3f]; snaps [%.1f]", name, fps, m->behind, m->on, m->past, m->again, m->left, m->head,
                m->bow, m->bow_left, m->waddle[0], m->waddle[1], m->shift[0], m->shift[1], m->drift, m->held, m->looks, m->tilt, m->off, m->snap);
            zox_tst_check(m->tilt > 0.03f && m->off < 0.05f, "[%s] at [%i]: on a slope its hips tilt [%.2f], its feet [%.3f] off it", name, fps, m->tilt, m->off);
            zox_tst_check(m->looks < 12, "[%s] at [%i]: its head was [%.1f] degrees off what it looks at", name, fps, m->looks);
            zox_tst_check(m->snap < 7, "[%s] at [%i]: its chest snapped at [%.1f] radians a second", name, fps, m->snap);
            zox_tst_check(m->behind > 0.08f && m->on > 0.05f, "[%s] at [%i]: its arm isn't carried, behind [%.2f] on [%.2f]", name, fps, m->behind, m->on);
            zox_tst_check(m->past > 0.02f, "[%s] at [%i]: its arm stopped dead", name, fps);
            zox_tst_check(m->left < 0.03f, "[%s] at [%i]: its arm still swings [%.3f] two seconds on", name, fps, m->left);
            zox_tst_check(m->head > 0.02f, "[%s] at [%i]: its head's stiff [%.3f]", name, fps, m->head);
            zox_tst_check(m->bow > 0.05f && m->bow_left < 0.05f, "[%s] at [%i]: landed it bowed [%.2f], left [%.2f]", name, fps, m->bow, m->bow_left);
            zox_tst_check(m->waddle[0] > 0.05f && m->waddle[1] > 0.05f, "[%s] at [%i]: no waddle [%.2f] [%.2f]", name, fps, m->waddle[0], m->waddle[1]);
            zox_tst_check(m->shift[0] > 0.05f && m->shift[1] > 0.05f, "[%s] at [%i]: stood stiff [%.2f] [%.2f]", name, fps, m->shift[0], m->shift[1]);
            zox_tst_check(m->drift < 0.003f, "[%s] at [%i]: shifting its weight a foot moved [%.4f]", name, fps, m->drift);
            zox_tst_check(m->held < 0.001f, "[%s] at [%i]: its held arm swung [%.3f]", name, fps, m->held);
            // (at 15 a short one's step is under three frames, how its arm was swinging as it stopped is by which it got)
            zox_tst_check(rate == 2 || fabsf(m->on - fine->on) < 0.35f * fine->on, "[%s] at [%i]: swung on [%.2f], [%.2f] at 60", name, fps, m->on, fine->on);
        }
    }
    zox_tst_check(zox_tst_bl[0][2].again > zox_tst_bl[0][1].again * 1.3f, "a long arm took [%.2f]s to swing back, a short one [%.2f]",
        zox_tst_bl[0][2].again, zox_tst_bl[0][1].again);
}

void zox_tsts_body_loose(void) {
    zox_tst_add("body_loose", zox_tst_body_loose_ready, zox_tst_body_loose_check, 30);
    zox_tst_set_setup("body_loose", NULL, 1);
}
