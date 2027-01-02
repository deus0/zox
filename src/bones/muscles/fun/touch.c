// What a body's limbs touch, and its bones as its muscles' step has them: placed as they're turned, each turned back out of
//  what it touches by its joints
typedef struct {
    entity e;
    int parent;             // its place in the body, -1 its skeleton's
    float4 pose;            // its wanted turn on its parent
    float4 pose_world;      // and the world's, all its parents as they're wanted
    float4 was, turned;     // its turn on its parent, last frame's and this one's
    float3 spin;            // its own axes
    float3 off;             // its joint from its parent's, at rest its parent's axes
    float3 point;           // where its joint is now
    float4 rotation;        // and how it's turned, the world's
    float easy;             // one over what it carries' inertia
    float3 from, to;        // its box from its joint, its own axes: a hand's round its fingers too, curled as they are
    entity root;            // its limb's: a shoulder, a thigh, the neck, 0 a trunk's
    byte gives;             // it gives way to what it touches (bone_gives)
    byte touched;
} body_bone;

// a point of a bone that may go no further
typedef struct {
    float3 point;           // from its joint in its own axes
    float3 normal;          // the way out
    float above;            // how far along that it stays over, the world's
} bone_touch;

typedef struct {
    body_bone bones[zox_bones_max];
    byte order[zox_bones_max];      // parents first
    int count;
    float3 point;           // its skeleton's place and turn
    float4 rotation;
    float3 up;
    float gravity;
    float scale;
} muscle_body;

static inline float4 muscle_parent_rotation(const muscle_body* b, const body_bone* bone) {
    return bone->parent < 0 ? b->rotation : b->bones[bone->parent].rotation;
}

static void muscle_place(muscle_body* b, body_bone* bone) {
    const float4 rotation = muscle_parent_rotation(b, bone);
    bone->point = float3_add(bone->parent < 0 ? b->point : b->bones[bone->parent].point, float4_rotate_float3(rotation, bone->off));
    bone->rotation = quaternion_rotate(rotation, bone->turned);
}

// Contacts: each point no further in than the ground's surface, its joints up its limb turned to bring it there, the easier
//  one turns the more of it
//  - all of them a few times over, so a hand on the floor and against a wall is out of both
#define touch_passes 8
#define touch_slop 0.0005f          // metres in, near enough
#define touch_turn_most 0.4f        // radians a joint turns at once
#define touch_faces 3               // a corner's
#define touch_straight 0.1f          // of its length a limb's joints are off the way it's pushed: less, it's straight
#define touch_shrug 0.2f            // of its arm's length its shoulder gives

// how it turns a joint: the way of it about its own axis, a hinge's one
static float3 touch_way(ecs* world, const muscle_body* b, const body_bone* bone, float3 point, float3 normal) {
    const float3 way = float3_cross(float3_sub(point, bone->point), normal);
    if (!zox_has(bone->e, JointHinge)) {
        return way;
    }
    const float3 axis = float4_rotate_float3(muscle_parent_rotation(b, bone), zox_getv(bone->e, JointAxis));
    return float3_scale(axis, float3_dot(way, axis));
}

// the whole body placed again, as its limbs were turned
static void muscle_place_all(muscle_body* b) {
    for (int i = 0; i < b->count; i++) {
        muscle_place(b, &b->bones[b->order[i]]);
    }
}

// a joint turned about its place, the world's, no further than it goes
static void touch_turn_by(ecs* world, const muscle_body* b, body_bone* bone, float4 by) {
    const float4 parent = muscle_parent_rotation(b, bone);
    bone->turned = bone_joint_limit(world, bone->e, quaternion_normalize2(quaternion_rotate(quaternion_inverse(parent),
        quaternion_rotate(by, quaternion_rotate(parent, bone->turned)))));
    bone->touched = 1;
}

static void touch_turn(ecs* world, muscle_body* b, body_bone* bone, float3 turn) {
    const float much = float3_length(turn);
    if (much > 1e-7f) {
        touch_turn_by(world, b, bone, quaternion_from_axis_angle(float3_scale(turn, 1 / much), fminf(much, touch_turn_most)));
    }
}

// a bone's joints up to its limb's root
static int touch_limb(const muscle_body* b, int from, int* chain) {
    int length = 0;
    for (int i = from; i >= 0; i = b->bones[i].e == b->bones[i].root ? -1 : b->bones[i].parent) {
        chain[length++] = i;
    }
    return length;
}

// a straight limb pushed along itself has no joint that turns it out: it starts to fold at its middle one (an elbow, the
//  way that bends), its root turning half as far back
static void touch_fold(ecs* world, muscle_body* b, int from, float3 point, float3 normal, float in) {
    int chain[zox_bones_max];
    const int length = touch_limb(b, from, chain);
    if (length < 2 || in <= touch_slop) {
        return;
    }
    const float3 root = b->bones[chain[length - 1]].point;
    const float3 along = float3_sub(point, root);
    const float all = float3_length(along);
    int middle = 0;
    for (int i = 0; i < length; i++) {
        const float3 lever = float3_sub(point, b->bones[chain[i]].point);
        if (float3_length(float3_cross(lever, normal)) > all * touch_straight) {
            return;
        }
        const float half = all * 0.5f;
        middle = fabsf(float3_length(lever) - half) < fabsf(float3_distance(point, b->bones[chain[middle]].point) - half) ? i : middle;
    }
    if (all < 1e-4f || middle == length - 1) {
        return;
    }
    body_bone* bend = &b->bones[chain[middle]];
    float3 axis = float3_cross(along, b->up);
    if (zox_has(bend->e, JointHinge)) {
        const float2 limits = zox_getv(bend->e, JointLimits);
        axis = float3_scale(float4_rotate_float3(muscle_parent_rotation(b, bend), zox_getv(bend->e, JointAxis)), limits.y > -limits.x ? 1 : -1);
    } else if (float3_length(axis) < all * touch_straight) {
        axis = float4_rotate_float3(bend->rotation, float3_right);
    }
    const float turn = clampf(sqrtf(in / all), touch_straight * 2, touch_turn_most * 0.5f);
    axis = float3_scale(float3_normalize(axis), turn);
    touch_turn(world, b, &b->bones[chain[length - 1]], float3_scale(axis, -1));
    muscle_place_all(b);
    touch_turn(world, b, bend, float3_scale(axis, 2));
    muscle_place_all(b);
}

// `from` the first joint it turns, its own or one up its limb
static float touch_out(ecs* world, muscle_body* b, int k, int from, const bone_touch* touch) {
    const float3 point = float3_add(b->bones[k].point, float4_rotate_float3(b->bones[k].rotation, touch->point));
    const float in = touch->above - float3_dot(point, touch->normal);
    if (in <= touch_slop) {
        return 0;
    }
    int chain[zox_bones_max];
    const int length = touch_limb(b, from, chain);
    float3 ways[zox_bones_max];
    float all = 0;
    for (int i = 0; i < length; i++) {
        ways[i] = touch_way(world, b, &b->bones[chain[i]], point, touch->normal);
        all += float3_dot(ways[i], ways[i]) * b->bones[chain[i]].easy;
    }
    if (all < 1e-9f) {
        return 0;
    }
    for (int i = length - 1; i >= 0; i--) {
        body_bone* bone = &b->bones[chain[i]];
        float3 turn = float3_scale(ways[i], bone->easy * in / all);
        touch_turn(world, b, bone, turn);
        muscle_place(b, bone);
    }
    return in;
}

// an end bound to its place, by the joints above it: a hand stays flat on what it holds
static float touch_hold(ecs* world, muscle_body* b, int k, const bone_bound* held) {
    const float3 point = float3_add(b->bones[k].point, float4_rotate_float3(b->bones[k].rotation, held->point));
    const float3 off = float3_sub(held->place, point);
    const float much = float3_length(off);
    if (much <= touch_slop) {
        return 0;
    }
    const float3 way = held->holds == bound_out ? held->normal : float3_scale(off, 1 / much);
    touch_fold(world, b, b->bones[k].parent, point, way, float3_dot(off, way));
    return touch_out(world, b, k, b->bones[k].parent, &(bone_touch) { held->point, way, float3_dot(held->place, way) });
}

// a foot on a leg as it's built
static byte bone_stands(ecs* world, const muscle_body* b, int k) {
    const int shin = b->bones[k].parent, thigh = shin < 0 ? -1 : b->bones[shin].parent;
    return thigh >= 0 && zox_has(b->bones[thigh].e, ThighBone);
}

// a leg on its planted foot: the ground holds its ankle and the body its hip, so its knee's as bent as they're apart and it
//  leans the way from one to the other. Its muscles have only the way its knee points left to turn, and its foot
static void touch_stand(ecs* world, muscle_body* b, int k, float3 place) {
    body_bone* foot = &b->bones[k];
    body_bone* shin = &b->bones[foot->parent];
    body_bone* thigh = &b->bones[shin->parent];
    const float3 upper = float3_sub(shin->point, thigh->point), lower = float3_sub(foot->point, shin->point);
    // (a bare one's has no hinge: about the way it's bent, its x straight)
    const byte hinged = zox_has(shin->e, JointHinge);
    const float3 across = float3_cross(upper, lower), rest = float4_rotate_float3(muscle_parent_rotation(b, shin), hinged ? zox_getv(shin->e, JointAxis) : float3_right);
    const float3 axis = hinged || float3_length(across) < float3_length(upper) * float3_length(lower) * 0.01f ? rest : float3_normalize(across);
    const float2 limits = hinged ? zox_getv(shin->e, JointLimits) : (float2) { 0, 1 };
    const float along = float3_dot(upper, axis) * float3_dot(lower, axis);
    const float3 from = physics3_flatten(upper, axis), to = physics3_flatten(lower, axis);
    const float sides = float3_length(from) * float3_length(to), apart = float3_distance(place, thigh->point);
    if (sides < 1e-9f || apart < 1e-4f) {
        return;
    }
    const float bent = acosf(clampf((apart * apart - float3_dot(upper, upper) - float3_dot(lower, lower) - 2 * along) / (2 * sides), -1, 1));
    const float turn = (limits.y > -limits.x ? bent : -bent) - float3_angle_about(from, to, axis);
    touch_turn_by(world, b, shin, quaternion_from_axis_angle(axis, turn));
    muscle_place(b, shin);
    muscle_place(b, foot);
    touch_turn_by(world, b, thigh, quaternion_from_to(float3_normalize(float3_sub(foot->point, thigh->point)),
        float3_normalize(float3_sub(place, thigh->point))));
    muscle_place(b, thigh);
    muscle_place(b, shin);
    foot->turned = bone_joint_limit(world, foot->e, quaternion_rotate(quaternion_inverse(shin->rotation), foot->pose_world));
    muscle_place(b, foot);
}

// a bone out of its ground's cells, its box's points in each face it's in: how deep it was
static float bone_ground_out(ecs* world, muscle_body* b, int k, collider_grid3* grid) {
    const body_bone* bone = &b->bones[k];
    const float3 half = float3_scale(float3_sub(bone->to, bone->from), 0.5f), middle = float3_add(bone->from, half);
    const float4 rotation = bone->rotation;
    const float3 at = bone->point;
    obb part = obb_new(float3_add(at, float4_rotate_float3(rotation, middle)), rotation, half);
    float in = 0, deep;
    float3 normal;
    int3 cell;
    for (int i = 0; i < touch_faces && collider_grid3_face_out(grid, &part, &normal, &deep, &cell); i++) {
        const obb face = collider_grid3_face(grid, cell, normal);
        float3 points[8];
        float depths[8];
        const int found = obb_touching(&part, &face, normal, 0, points, depths);
        float3 middle_point = float3_zero;
        for (int j = 0; j < found; j++) {
            middle_point = float3_add(middle_point, float3_scale(points[j], 1.0f / found));
        }
        touch_fold(world, b, k, middle_point, normal, found ? deep : 0);
        for (int j = 0; j < found; j++) {
            const float3 point = float4_rotate_float3(quaternion_inverse(rotation), float3_sub(points[j], at));
            in = fmaxf(in, touch_out(world, b, k, k, &(bone_touch) { point, normal, float3_dot(points[j], normal) + depths[j] }));
        }
        part.centre = float3_add(part.centre, float3_scale(normal, deep + touch_slop));  // out of this one, what else it's in
    }
    return in;
}

// how far a point is in a leg from one joint to the next, thick round, by how far along normal it has to go. 0 past it
static float hang_in(float3 point, float3 from, float3 to, float thick, float3 normal) {
    const float3 along = float3_sub(to, from), off = float3_sub(point, from);
    const float share = clampf(float3_dot(off, along) / fmaxf(float3_dot(along, along), 1e-9f), 0, 1);
    const float3 away = float3_sub(off, float3_scale(along, share));
    const float out = float3_dot(away, normal), beside = float3_dot(away, away) - out * out;
    return beside < thick * thick ? fmaxf(0, sqrtf(thick * thick - beside) - out) : 0;
}

// a bone of cloth that hangs out of its wearer's legs, each round as it's thick: pushed the way it lies from that leg at rest (a tail straight back), never through to its
//  other side. No further out than it is at rest, where it lies on one
#define hang_points 3       // down it, its end the last
static float bone_hang_out(ecs* world, muscle_body* b, int k) {
    body_bone* bone = &b->bones[k];
    const float3 rest = zox_getv(bone->e, BonePosition), middle = zox_getv(bone->e, BoneCentre);
    float most = touch_slop;
    float3 turn = float3_zero;
    for (int i = 0; i < b->count; i++) {
        const body_bone* end = &b->bones[b->order[i]];
        const body_bone* leg = end->parent < 0 ? NULL : &b->bones[end->parent];
        if (!leg || !zox_valid(leg->root) || !zox_has(leg->root, ThighBone)) {
            continue;
        }
        const float thick = fminf(leg->to.x - leg->from.x, leg->to.z - leg->from.z) * 0.5f;
        const float3 leg_rest = zox_getv(leg->e, BonePosition), end_rest = zox_getv(end->e, BonePosition);
        float3 out = float3_sub(middle, leg_rest);
        out.y = 0;
        if (float3_length(out) < 1e-5f) {
            continue;
        }
        out = float3_normalize(out);
        const float3 normal = float4_rotate_float3(leg->rotation, out);      // (off it as it's turned: up too over a thigh that's lifted)
        for (byte n = 1; n <= hang_points; n++) {
            const float3 point = { (bone->from.x + bone->to.x) * 0.5f, bone->from.y * n / hang_points, (bone->from.z + bone->to.z) * 0.5f };
            const float3 at = float3_add(bone->point, float4_rotate_float3(bone->rotation, point));
            const float lay = hang_in(float3_add(rest, float3_scale(point, 1 / b->scale)), leg_rest, end_rest, thick / b->scale, out) * b->scale;
            const float in = hang_in(at, leg->point, end->point, thick, normal) - fmaxf(lay, 0);
            if (in > most) {
                const float3 way = touch_way(world, b, bone, at, normal);
                const float much = float3_dot(way, way);
                most = in;
                turn = much < 1e-9f ? float3_zero : float3_scale(way, in / much);
            }
        }
    }
    if (most <= touch_slop) {
        return 0;
    }
    // (itself alone: those above it are out by their own, and the next still hangs the way it did)
    touch_turn(world, b, bone, turn);
    muscle_place(b, bone);
    for (int i = 0; i < b->count; i++) {
        body_bone* next = &b->bones[i];
        if (next->parent == k && zox_has(next->e, HangBone)) {
            next->turned = bone_joint_limit(world, next->e, quaternion_rotate(quaternion_inverse(muscle_parent_rotation(b, next)), next->rotation));
        }
    }
    return most;
}

// its limbs that give way out of what they touch (an arm of a living body, any limp one) and to what they hold; its
//  fingers go by their hand
static void body_touches_out(ecs* world, muscle_body* b, collider_grid3* grid) {
    float in = 1;
    for (byte pass = 0; pass < touch_passes && in > touch_slop; pass++) {
        in = 0;
        for (int i = 0; i < b->count; i++) {
            const int k = b->order[i];
            const entity e = b->bones[k].e;
            const bone_bound* held = &zox_get(e, BoneBound)->value;
            if (held->holds && bone_stands(world, b, k)) {
                touch_stand(world, b, k, held->place);
                continue;
            }
            if (!b->bones[k].gives || zox_has(e, FingerBone)) {
                continue;
            }
            float off = held->holds ? touch_hold(world, b, k, held) : 0;
            off = fmaxf(off, grid->solids ? bone_ground_out(world, b, k, grid) : 0);
            off = fmaxf(off, zox_has(e, HangBone) ? bone_hang_out(world, b, k) : 0);
            if (off > 0) {
                muscle_place_all(b);
            }
            in = fmaxf(in, off);
        }
    }
}

// what its straight arm's still short of what it holds, its shoulder gives (a shrug, as the ik's): for this frame only, the
//  ik places it again
static void body_shoulders_give(ecs* world, muscle_body* b) {
    for (int i = 0; i < b->count; i++) {
        const body_bone* bone = &b->bones[b->order[i]];
        if (!zox_has(bone->e, BoneBound) || zox_get(bone->e, BoneBound)->value.holds != bound_to) {
            continue;
        }
        int root = b->order[i];
        while (root >= 0 && b->bones[root].e != bone->root) {
            root = b->bones[root].parent;
        }
        if (root < 0 || !zox_has(bone->root, ShoulderBone)) {
            continue;
        }
        const bone_bound* held = &zox_get(bone->e, BoneBound)->value;
        const float3 off = float3_sub(held->place, float3_add(bone->point, float4_rotate_float3(bone->rotation, held->point)));
        const float much = float3_length(off), most = float3_distance(bone->point, b->bones[root].point) * touch_shrug;
        if (much > touch_slop) {
            const float3 by = float4_rotate_float3(quaternion_inverse(muscle_parent_rotation(b, &b->bones[root])), float3_scale(off, fminf(1, most / much)));
            b->bones[root].off = float3_add(b->bones[root].off, by);
            zox_setm(bone->root, LocalPosition3D, float3_scale(b->bones[root].off, 1 / b->scale));
            muscle_place_all(b);
        }
    }
}
