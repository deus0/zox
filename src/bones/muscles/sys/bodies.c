// Parts as bodies (doc/design/physics.md Bodies: an active ragdoll), a near skeleton's (SimulationNear, fun/bodies.c)
//  - each bone a body on its joint (Jointed): its Omega3D its joint's spin, in its own frame as a body's (physics3_turn),
//    its LocalRotation3D its turn on its parent; the hierarchy keeps it on its pivot (BonePosition), so a joint never
//    comes apart
//  - its pose is what it's asked for (JointPose), its muscle turns it there (fun/muscle.c). It's a turn over the whole
//    body: a chest still on its way leaves its arm more to turn, not its hand off its place
//  - a game's can be loose on their joints (limb_loose, fun/loose.c): carried off they trail, stopped they swing on
//  - its joint's limits hold it whatever asks (joint_limit: a hinge's bend, a ball's twist and swing, parts/sys/bones.c)
//  - its limbs are stopped by what they touch, the terrain's cells round it (BoneGround) as they're turned (fun/touch.c)
//  - its spin is what it turned by, so what stopped it (a limit, the ground) leaves it none to go on with
//  - a tentacle (TentacleBone) trails: its weight, the air and weak muscles, all of its bones' turns out of how it's carried
//  - cloth that hangs (HangBone) as a tentacle does, heavier, straight down when its body's upright. Its wearer's legs push it
//  - limp (Limp: dead, playing dead): no muscles, its limbs' weight swings them; its trunk is held by the body's box
//  - zoxp_locals, last of the bones' there: after every pose writer, before the hierarchy places them. No merge before it: its limbs are posed by the same
//    worker (zoxp_locals' ik walks skeletons, tst pose_frame)
#define bone_step_share 0.4f        // of a cell a limb goes at once
#define bone_steps_most 6
#define limb_rests 0.03f            // metres or radians a second, slower it lies still
#define bone_joined_rate 60.0f      // of its gap a second, one its pose still has at once

// its limb's root, 0 a trunk's: a shoulder, a thigh, the neck, a tentacle's first
static entity bone_limb_root(ecs* world, entity bone) {
    for (; zox_valid(bone) && zox_has(bone, Bone); bone = zox_get_parent(world, bone)) {
        if (zox_has(bone, ShoulderBone) || zox_has(bone, ThighBone) || zox_has(bone, HeadBone) ||
            zox_has(bone, TentacleBone))
        {
            return bone;
        }
    }
    return 0;
}

// a limb that gives way to what it touches: an arm of its own (not XR's held one), a leg, a tentacle, any limp one. The others' body does
//  (terrains collisions asks too)
static inline byte bone_root_gives(ecs* world, entity root, byte limp) {
    return zox_valid(root) && (limp || zox_has(root, ThighBone) || zox_has(root, TentacleBone) || (zox_has(root, ShoulderBone) && !zox_has(root, IKHeld)));
}

byte bone_gives(ecs* world, entity bone, byte limp) {
    return bone_root_gives(world, bone_limb_root(world, bone), limp);
}

static void muscle_order(muscle_body* b, int i, byte* placed) {
    if (placed[i]) {
        return;
    }
    placed[i] = 1;
    if (b->bones[i].parent >= 0) {
        muscle_order(b, b->bones[i].parent, placed);
    }
    b->order[b->count++] = i;
}

// its bones as they were left and what's asked of them
static int muscle_body_get(ecs* world, entity skeleton, const BoneLinks* links, const skeleton_now* now, muscle_body* b) {
    const entity owner = zox_get_parent(world, skeleton);
    const int count = int_min(links->length, zox_bones_max);
    const float3 gravity = zox_valid(owner) && zox_has(owner, Gravity3D) ? zox_getv(owner, Gravity3D) : (float3) { 0, -9.8f, 0 };
    b->point = now->now_position;
    b->rotation = now->now_rotation;
    b->up = physics3_up(gravity);
    b->gravity = float3_length(gravity);
    b->count = 0;
    const float scale = zox_has(skeleton, Scale1) ? zox_getv(skeleton, Scale1) : 1;
    b->scale = scale;
    byte placed[zox_bones_max] = { 0 };
    for (int i = 0; i < count; i++) {
        const entity e = links->value[i];
        body_bone* bone = &b->bones[i];
        *bone = (body_bone) { .e = e, .parent = -1 };
        const entity parent = zox_valid(e) ? zox_get_parent(world, e) : 0;
        placed[i] = !zox_valid(parent) || !zox_has(parent, Rotation3D) || !zox_has(e, Jointed) || !zox_has(e, JointDrive);
        if (placed[i]) {
            continue;
        }
        for (int k = 0; k < count && parent != skeleton && bone->parent < 0; k++) {
            bone->parent = links->value[k] == parent ? k : -1;
        }
        bone->was = quaternion_rotate(quaternion_inverse(zox_getv(parent, Rotation3D)), zox_getv(e, Rotation3D));
        bone->pose = bone_pose(world, e);
        bone_pose_set(world, e, bone->pose);    // one nobody asks anything of stays as it is
        bone->spin = zox_getv(e, Omega3D);
        bone->off = zox_has(parent, Scale3) ? float3_multiply(zox_getv(e, LocalPosition3D), zox_getv(parent, Scale3)) :
            float3_scale(zox_getv(e, LocalPosition3D), scale);     // (a bell squeezed takes what hangs from it along)
        bone->root = bone_limb_root(world, e);
        const float inertia = zox_get(e, JointLoad)->value.inertia;
        bone->easy = 1 / fmaxf(inertia, 1e-6f);
    }
    for (int i = 0; i < count; i++) {
        muscle_order(b, i, placed);
    }
    return count;
}

// one still turned to its pose at once: a tracked body's (XR's) and a first person one's
static byte bone_joined(ecs* world, entity root, byte tracked) {
    return tracked || (zox_valid(root) && (zox_has(root, HeadHeld) || zox_has(root, IKHeld)));
}

// a tracked hand and head go past their joints' limits, as the player's do
static inline byte bone_free(ecs* world, entity root) {
    return zox_valid(root) && (zox_has(root, HeadHeld) || zox_has(root, IKHeld));
}

// what it holds in its hand pulls an arm's joint down by, and how far off it's held
static float bone_held(ecs* world, entity hand, const body_bone* bone, float* off, float3* lever) {
    *off = 0;
    if (!zox_valid(hand) || !zox_has(hand, HandLoad) || !zox_getv(hand, HandLoad)) {
        return 0;
    }
    entity e = hand;
    while (zox_valid(e) && zox_has(e, Bone) && e != bone->e) {
        e = zox_get_parent(world, e);
    }
    if (e != bone->e) {
        return 0;
    }
    *lever = float3_sub(zox_getv(hand, Position3D), zox_getv(bone->e, Position3D));
    *off = float3_length(*lever);
    return zox_getv(hand, HandLoad);
}

// how loose it is on its joint: a limb the ik has (a planted foot's, a hand on its target) isn't
static float bone_loose_share(ecs* world, entity skeleton, const body_bone* bone) {
    if (limb_loose <= 0 || !zox_valid(bone->root) || zox_has(bone->e, FingerBone)) {
        return 0;
    }
    const float weight = zox_has(bone->root, IKWeight) ? zox_getv(bone->root, IKWeight) : 0;
    if (zox_has(bone->root, HeadBone)) {
        const byte looks = zox_has(skeleton, LookTarget) && zox_valid(zox_getv(skeleton, LookTarget));
        return limb_loose * head_loose_share * (looks ? head_loose_look : 1);
    }
    return limb_loose * (1 - fminf(1, weight));
}

static void bone_muscle_turn(ecs* world, entity skeleton, muscle_body* b, body_bone* bone, entity hand, float dt, float tone, byte tracked, float rate) {
    const float4 parent = muscle_parent_rotation(b, bone);
    const float4 asked = bone->parent < 0 ? b->rotation : b->bones[bone->parent].pose_world;
    const byte free = bone_free(world, bone->root);
    float4 pose = free ? bone->pose : bone_joint_limit(world, bone->e, bone->pose);
    const joint_load* load = &zox_get(bone->e, JointLoad)->value;
    float off;
    float3 lever = float3_zero;
    const float held = bone_held(world, hand, bone, &off, &lever);
    joint_drive* drive = &zox_getm(bone->e, JointDrive)->value;
    float4 loose = quaternion_identity;
    const byte joined = bone_joined(world, bone->root, tracked);
    if (limb_loose > 0 && !joined) {
        muscle_place(b, bone);
        const float3 went = float3_scale(float3_sub(bone->point, zox_getv(bone->e, Position3D)), 1 / dt);
        const float3 turned = float3_scale(physics3_rotation_turn(quaternion_rotate(parent, quaternion_inverse(zox_getv(zox_get_parent(world, bone->e), Rotation3D)))), 1 / dt);
        const float3 moment = float3_add(float3_scale(float4_rotate_float3(quaternion_rotate(parent, bone->was), load->centre), load->mass), float3_scale(lever, held));
        loose = muscle_loose(drive, moment, load->inertia + held * off * off, parent, went, turned, bone_loose_share(world, skeleton, bone), b->gravity, dt);
    }
    const float3 goes = muscle_goes(drive, pose, dt);
    if (!float4_equals(loose, quaternion_identity)) {
        pose = bone_joint_limit(world, bone->e, quaternion_rotate(loose, pose));
    }
    bone->pose_world = quaternion_rotate(asked, pose);
    float4 target = quaternion_rotate(quaternion_inverse(parent), bone->pose_world);
    target = free ? target : bone_joint_limit(world, bone->e, target);
    const float3 gap = physics3_rotation_turn(quaternion_rotate(quaternion_inverse(bone->was), target));
    if (joined) {
        bone->spin = float3_scale(gap, fminf(rate, 1 / dt));
        return;
    }
    const float quick = muscle_quick(load, held, off, b->gravity) * tone;
    float3 pulled = float3_zero;
    if (held) {
        const float inertia = fmaxf(load->inertia + held * off * off, 1e-6f);
        pulled = float4_rotate_float3(quaternion_inverse(quaternion_rotate(parent, bone->was)),
            float3_scale(float3_cross(lever, b->up), -held * b->gravity / inertia));
    }
    bone->spin = muscle_spin(bone->spin, gap, goes, pulled, quick, muscle_fastest * tone, dt);
}

static void bone_limp_turn(ecs* world, muscle_body* b, body_bone* bone, float dt) {
    if (!zox_valid(bone->root)) {
        bone->spin = float3_zero;
        return;
    }
    bone->spin = limp_spin(bone->spin, &zox_get(bone->e, JointLoad)->value, quaternion_rotate(muscle_parent_rotation(b, bone), bone->was),
        b->up, b->gravity, dt);
}

// a tentacle's: how its place moved since last frame carries it, the body under it, its squeeze and the bones before it
static void bone_trail_turn(ecs* world, muscle_body* b, body_bone* bone, float dt) {
    const float4 parent = muscle_parent_rotation(b, bone);
    muscle_place(b, bone);
    const float3 carried = float3_scale(float3_sub(bone->point, zox_getv(bone->e, Position3D)), 1 / dt);
    const byte hangs = zox_has(bone->e, HangBone);
    joint_load load = zox_get(bone->e, JointLoad)->value;
    load.centre = hangs ? (float3) { 0, -float3_length(load.centre), 0 } : load.centre;     // (it's cut to hang as it does at rest)
    const float4 turned = trail_turned(zox_getv(bone->e, Rotation3D), quaternion_rotate(parent, bone->pose), &load,
        float3_scale(b->up, -b->gravity * (hangs ? hang_fall : trail_fall)), carried, dt);
    bone->spin = float3_scale(physics3_rotation_turn(quaternion_rotate(quaternion_inverse(quaternion_rotate(parent, bone->was)), turned)), 1 / dt);
}

// its limbs' boxes, a hand's round its fingers as they're curled now
static void muscle_boxes(ecs* world, muscle_body* b) {
    for (int i = 0; i < b->count; i++) {
        body_bone* bone = &b->bones[b->order[i]];
        if (!bone->gives || !zox_has(bone->e, BoneSize)) {
            bone->gives = 0;
            continue;
        }
        const float scale = zox_has(bone->e, Scale1) ? zox_getv(bone->e, Scale1) : 1;
        const float3 middle = float3_scale(float3_sub(zox_getv(bone->e, BoneCentre), zox_getv(bone->e, BonePosition)), scale);
        const float3 half = float3_scale(zox_getv(bone->e, BoneSize), scale);
        bone->from = float3_sub(middle, half);
        bone->to = float3_add(middle, half);
        if (!zox_has(bone->e, FingerBone)) {
            continue;
        }
        int hand = bone->parent;
        while (hand >= 0 && zox_has(b->bones[hand].e, FingerBone)) {
            hand = b->bones[hand].parent;
        }
        if (hand >= 0) {
            const float3 end = float3_add(bone->point, float4_rotate_float3(bone->rotation, float3_scale(middle, 2)));
            const float3 tip = float4_rotate_float3(quaternion_inverse(b->bones[hand].rotation), float3_sub(end, b->bones[hand].point));
            const float3 thick = float3_single(fminf(half.x, fminf(half.y, half.z)));
            b->bones[hand].from = float3_min(b->bones[hand].from, float3_sub(tip, thick));
            b->bones[hand].to = float3_max(b->bones[hand].to, float3_add(tip, thick));
        }
    }
}

// all its bones turned by a part of this frame's spin, and placed
static void body_turned(ecs* world, muscle_body* b, float dt, byte limp) {
    for (int i = 0; i < b->count; i++) {
        body_bone* bone = &b->bones[b->order[i]];
        physics3_turn(&bone->turned, float3_scale(bone->spin, dt), dt);
        if (limp || !bone_free(world, bone->root)) {
            bone->turned = bone_joint_limit(world, bone->e, bone->turned);
        }
        muscle_place(b, bone);
    }
}

// a limp body out of what it lies in (its box settled, a block set there), how it lies from then on: held up still, it's left
//  so, not in the ground. If it was out of it already
static byte body_lies(ecs* world, muscle_body* b, collider_grid3* grid) {
    for (int i = 0; i < b->count; i++) {
        body_bone* bone = &b->bones[b->order[i]];
        bone->turned = bone->was;
        bone->gives = bone_root_gives(world, bone->root, 1);
        muscle_place(b, bone);
    }
    muscle_boxes(world, b);
    body_touches_out(world, b, grid);
    byte clear = 1;
    for (int i = 0; i < b->count; i++) {
        body_bone* bone = &b->bones[b->order[i]];
        bone->was = bone->turned;
        clear &= !bone->touched;
        bone->touched = 0;
    }
    return clear;
}

// how far its limbs' ends went, the most
static float body_went(ecs* world, const muscle_body* b, const skeleton_now* now) {
    float most = 0;
    for (int i = 0; i < b->count; i++) {
        const body_bone* bone = &b->bones[b->order[i]];
        if (bone->gives && !zox_has(bone->e, FingerBone)) {
            const float3 end = float3_scale(float3_add(bone->from, bone->to), 0.5f);
            const float3 was = float3_add(zox_getv(bone->e, Position3D), float4_rotate_float3(zox_getv(bone->e, Rotation3D), end));
            most = fmaxf(most, float3_distance(skeleton_now_point(now, was), float3_add(bone->point, float4_rotate_float3(bone->rotation, end))));
        }
    }
    return most;
}

// where it ended up, and the spin it goes on with: no more than what it turned by
//  - limp and held up, it lies still once it turned less than its weight alone would have turned it: what holds it up takes that
//  - if it lies still
static byte muscle_bone_set(ecs* world, body_bone* bone, byte limp, float gravity, float dt) {
    const float3 went = float3_scale(physics3_rotation_turn(quaternion_rotate(quaternion_inverse(bone->was), bone->turned)), 1 / dt);
    const float fast = float3_length(bone->spin), real = float3_length(went);
    const joint_load* load = &zox_get(bone->e, JointLoad)->value;
    const float falls = load->inertia > 1e-9f ? gravity * load->mass * float3_length(load->centre) / load->inertia * dt : 0;
    if (limp && bone->touched && real < falls) {
        bone->turned = bone->was;       // held up it lies still
        bone->spin = float3_zero;
    } else {
        bone->spin = real > fast && real > 1e-6f ? float3_scale(went, fast / real) : went;
    }
    zox_setm(bone->e, Omega3D, bone->spin);
    zox_setm(bone->e, LocalRotation3D, bone->turned);
    if (limp && !zox_has(bone->e, WornBone)) {
        bone_pose_set(world, bone->e, bone->turned);   // got up, it goes on from how it lay (gear goes back on as it was worn)
    }
    return float3_length(bone->spin) < limb_rests;
}

// a body on its way, not only its limbs: one lying limp wakes by it (rest.c)
byte limbs_go(float3 velocity, float3 omega) {
    return float3_length(velocity) > limb_rests || float3_length(omega) > limb_rests;
}

static void body_muscles(ecs* world, entity skeleton, const BoneLinks* links, MuscleTone* tone, float dt) {
    muscle_body b;
    const skeleton_now now = skeleton_now_get(world, skeleton);
    const int count = muscle_body_get(world, skeleton, links, &now, &b);
    // a tracked body (XR's: its head held, its lean the view's) is joined to its pose; a first person one too, all
    //  the way each frame: the camera on its head turned with whatever its chest and neck lagged (tst touch_punch)
    const entity head = zox_get_link(world, skeleton, HeadBoneLink);
    const byte held = zox_valid(head) && zox_has(head, HeadHeld);
    const byte viewed = !held && zox_valid(head) && zox_valid(zox_get_child_by_id(world, head, zox_id(Camera)));
    const byte limp = zox_has(skeleton, Limp);
    const byte lay = limp && !tone->value;      // limp before this frame, so its ground was gathered as far as its limbs go
    tone->value = limp ? 0 : fminf(1, tone->value + dt / muscle_wakes);
    const entity hand = zox_get_link(world, skeleton, HandBoneLink);
    const bone_ground* ground = &zox_get(skeleton, BoneGround)->value;
    collider_grid3 grid = { .solids = ground->cells.size.x ? &ground->cells : NULL, .scale = ground->cells.scale };
    const byte clear = limp && grid.solids && body_lies(world, &b, &grid);
    for (int i = 0; i < b.count; i++) {
        body_bone* bone = &b.bones[b.order[i]];
        bone->gives = bone_root_gives(world, bone->root, limp);
        if (limp) {
            bone_limp_turn(world, &b, bone, dt);
        } else if (zox_valid(bone->root) && zox_has(bone->root, TentacleBone)) {
            bone_trail_turn(world, &b, bone, dt);
        } else {
            bone_muscle_turn(world, skeleton, &b, bone, hand, dt, fmaxf(tone->value, 0.02f), held || viewed, viewed ? 1 / dt : bone_joined_rate);
        }
        bone->turned = bone->was;
        physics3_turn(&bone->turned, float3_scale(bone->spin, dt), dt);
        if (limp || !bone_free(world, bone->root)) {
            bone->turned = bone_joint_limit(world, bone->e, bone->turned);
        }
        muscle_place(&b, bone);
    }
    muscle_boxes(world, &b);
    // a quick limb goes there in steps no longer than a cell's half: it would be past a wall before it's in it
    const int steps = grid.solids ? int_min(1 + (int) (body_went(world, &b, &now) / (grid.scale * bone_step_share)), bone_steps_most) : 1;
    for (int i = 0; i < b.count && steps > 1; i++) {
        b.bones[b.order[i]].turned = b.bones[b.order[i]].was;
    }
    for (int k = 0; k < steps; k++) {
        if (steps > 1) {
            body_turned(world, &b, dt / steps, limp);
        }
        body_touches_out(world, &b, &grid);
    }
    body_shoulders_give(world, &b);
    const entity owner = zox_get_parent(world, skeleton);
    byte rests = lay && clear && zox_has(owner, Velocity3D);
    for (int i = 0; i < count; i++) {
        if (zox_valid(b.bones[i].e) && zox_has(b.bones[i].e, JointDrive)) {
            rests &= muscle_bone_set(world, &b.bones[i], limp, b.gravity, dt);
        }
    }
    if (rests && !limbs_go(zox_getv(owner, Velocity3D), zox_has(owner, Omega3D) ? zox_getv(owner, Omega3D) : float3_zero)) {
        zox_add(skeleton, LimbsRest);
    }
}

void bone_bodies_system(iter* it) {
    zox_sys_on_begin();
    const float dt = (float) zox_delta_time;
    if (!(dt > 0)) {
        return;
    }
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(BoneLinks);
    zox_sys_out(Mass);
    zox_sys_out(MuscleTone);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(BoneLinks, bones);
        zox_sys_o(Mass, mass);
        zox_sys_o(MuscleTone, tone);
        if (!mass->value) {
            body_weigh(world, e, bones, mass);
            body_loads(world, e, bones);
        }
        body_muscles(world, e, bones, tone, dt);
    }
    zox_sys_on_end();
} zoxd_system(bone_bodies_system);
