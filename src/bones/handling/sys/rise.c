// Getting up by its own limbs (Balance's states from balance_rolling to balance_rising: bones/sys/balance.c goes from one to the
//  next as each is done, and turns its box to where this has it)
//  - rolling: over onto its front, its upper arm reaching across to where that hand will press, its upper knee drawn up
//  - pressing: its palms flat on the ground beside its chest, its elbows straighten, its hips go up and back as its knees come in
//    under them: on its hands and knees
//  - kneeling: the foot of that knee steps to where it'll stand, its hands on the ground as long as they reach, then one to the knee
//  - rising: its hips up over that foot, the other foot after it, its chest upright last
//  - all by its own bones' lengths, so any body with two legs does it, one without arms with its chest on the ground till its knees
//    are in. Another number of legs, or propped up against something (Balance's side 0): upright as its legs fold under it
//  - its limbs lead: a hand or foot has its place on the ground and is held there (LimbHold, leg_ik.c's BoneBound), its hips are
//    as high as they hold them (held: its skeleton moved off where its box lies, as FeetDrop moves it), its shoulders over its hips.
//    A state goes on only while they're where they press and its box has kept up: hindered too long it lies down again
//  - its hands' places are asked of the ground (SurfaceProbe), its feet's have FootLift
//  - zoxp_follow: after physics moved its box, before its hands are placed (hands.c) and its limbs solved
#define rise_roll_step 1.1f             // radians ahead its box is asked to roll
#define rise_rolled 0.35f               // radians off its front it's there: its hands are down by then
#define rise_roll_ease 0.2f             // seconds it starts over
#define rise_press_time 0.6f            // seconds each takes, nothing in its way
#define rise_kneel_time 0.45f
#define rise_up_time 0.55f
#define rise_arm 0.92f                  // of their length its arms straighten to
#define rise_thigh 0.97f                // of its thigh its hips are over its knees
#define rise_knee_from 0.7f             // of its kneeling, its foot down: its hands are off the ground, one to its knee
#define rise_knee_till 0.4f             // of its rising, a hand is on its knee
#define rise_wide 0.3f                  // of its arm its hands are out from its shoulders
#define rise_hips_back 0.25f            // of it its shoulders end up behind its hands: its wrists bend no further
#define rise_kneels_body 1.1f           // radians its box is up as it kneels on one knee
#define rise_kneels_chest 0.6f          // and its chest
#define rise_behind 0.5f                // radians its box may be behind its limbs
#define rise_hand_high 0.35f            // of an arm over its place, a palm has got to the ground (under a low chest it can't lie flat yet)
#define rise_hand_off 0.3f              // and off it beside where it was to go: caught under it, a hand presses from where it is
#define rise_hand_gives 0.8f            // so much more a second
#define rise_hand_turn 12.0f            // a second, how fast a palm turns from the ground to a knee
#define rise_foot_off 0.2f              // and of a leg, a foot
#define rise_toes_back 1.1f             // radians its toes point back, kneeling
#define rise_step_lift 0.12f            // of its leg a foot steps up
#define rise_weight_rate 6.0f
#define rise_held_rate 10.0f            // how fast it's back on its box, nothing holding it up
#define rise_unfold 0.2f                // radians ahead a body not on its hands and knees is asked to turn

typedef struct {
    ik_leg leg;
    float3 rest;        // its ankle's place standing, off its body's middle
    float upper, lower;
    float toes;         // how far past its ankle they reach
    float knee;         // half as thick as it is there
    byte leads;         // its knee's drawn up first, its foot down first
} rise_leg;

typedef struct {
    float ahead;        // its hips' place along its heading, off its middle
    float high;         // over the ground
    float body, chest;  // radians up from lying on its front, its box and its upper body
} rise_pose;

typedef struct {
    const handling_body* b;
    float3 up, ahead, left;
    float3 ground;      // under its middle
    float was, now;     // of its state, the frame before and this one
    float3 hips;        // off its middle, standing
    float shoulders, arm, trunk;    // its top pair's height off its middle, their length (0 none), its hips to there
    rise_leg legs[walk_legs_max];
    int count;
} rise_body;

// metres a body lying down is over the ground its box would lie on: a capsule stands up however it's turned, its middle stays as high
static float rise_drop(ecs* world, const handling_body* b) {
    physics3_capsule capsule;
    const obb box = obb_new(b->at, b->rotation, b->half);
    return physics3_capsule_of(world, b->owner, &capsule) ? fmaxf(0, capsule.height * 0.5f - float3_dot(capsule.offset, b->ways.up) - obb_reach(&box, b->ways.up)) : 0;
}

// how far through a part of its state it is
static inline float rise_part(float t, float from, float to) {
    return float_smoothstep((t - from) / (to - from));
}

static void rise_body_get(ecs* world, const handling_body* b, const BoneLinks* bones, const body_balance* balance, rise_body* r) {
    const float scale = zox_has(b->skeleton, Scale1) ? zox_getv(b->skeleton, Scale1) : 1;
    const obb box = obb_new(b->at, b->rotation, b->half);
    *r = (rise_body) { .b = b, .up = b->ways.up, .ahead = balance->heading, .left = float3_cross(b->ways.up, balance->heading),
        .ground = float3_sub(b->at, float3_scale(b->ways.up, obb_reach(&box, b->ways.up) + rise_drop(world, b))), .was = balance->done };
    for (int i = 0; i < bones->length && r->count < walk_legs_max; i++) {
        const entity thigh = bones->value[i];
        rise_leg* leg = &r->legs[r->count];
        if (!zox_valid(thigh) || !zox_has(thigh, ThighBone) || !zox_has(thigh, FootPlant) || !ik_leg_find(world, thigh, &leg->leg)) {
            continue;
        }
        const entity foot = leg->leg.foot;
        const float3 hip = float3_scale(zox_getv(thigh, BonePosition), scale), knee = float3_scale(zox_getv(leg->leg.calf, BonePosition), scale);
        const float3 size = zox_getv(leg->leg.calf, BoneSize);
        leg->rest = float3_scale(zox_getv(foot, BonePosition), scale);
        leg->upper = float3_distance(hip, knee);
        leg->lower = float3_distance(knee, leg->rest);
        leg->toes = scale * (zox_getv(foot, BoneCentre).z - zox_getv(foot, BonePosition).z + zox_getv(foot, BoneSize).z);
        leg->knee = scale * fminf(size.x, size.z);
        leg->leads = leg->rest.x * balance->side < 0;
        r->hips = float3_add(r->hips, hip);
        r->count++;
    }
    r->hips = float3_scale(r->hips, 1.0f / int_max(1, r->count));
    r->shoulders = b->half.y * 0.5f;
    for (int i = 0; i < b->count; i++) {
        const float high = zox_getv(b->limbs[i].root, BonePosition).y * scale;
        if (!b->limbs[i].is_head && (!r->arm || high > r->shoulders)) {
            r->shoulders = high;
            r->arm = b->limbs[i].length;
        }
    }
    r->trunk = fmaxf(0.01f, r->shoulders - r->hips.y);
}

static inline float3 rise_point(const rise_body* r, float left, float ahead, float high) {
    return float3_add(r->ground, float3_add(float3_scale(r->left, left), float3_add(float3_scale(r->ahead, ahead), float3_scale(r->up, high))));
}

// lying on its front, on its hands and knees, on one knee, stood
static inline rise_pose rise_lies(const rise_body* r) {
    return (rise_pose) { r->hips.y, r->b->half.z - r->hips.z, 0, 0 };
}

static rise_pose rise_crawls(const rise_body* r) {
    const float high = r->legs[0].upper * rise_thigh + r->legs[0].knee;
    const float over = r->arm ? r->arm * rise_arm : r->b->half.z;
    const float chest = asinf(clampf((over - high) / r->trunk, -0.4f, 0.8f));
    return (rise_pose) { r->shoulders - rise_hips_back * r->arm - r->trunk * cosf(chest), high, chest, chest };
}

static rise_pose rise_kneels(const rise_body* r) {
    const rise_pose crawls = rise_crawls(r);
    return (rise_pose) { crawls.ahead * 0.8f, crawls.high * 1.08f, rise_kneels_body, fmaxf(crawls.chest, rise_kneels_chest) };
}

static inline rise_pose rise_stands(const rise_body* r) {
    return (rise_pose) { r->hips.z, r->hips.y + r->b->half.y, (float) M_PI_2, (float) M_PI_2 };
}

// from one to another, each of it at its own time
static inline rise_pose rise_between(rise_pose from, rise_pose to, float ahead, float high, float body, float chest) {
    return (rise_pose) { float_lerp(from.ahead, to.ahead, ahead), float_lerp(from.high, to.high, high), float_lerp(from.body, to.body, body),
        float_lerp(from.chest, to.chest, chest) };
}

static rise_pose rise_pose_now(const rise_body* r, byte state) {
    const float t = r->now;
    if (state == balance_kneeling) {
        return rise_between(rise_crawls(r), rise_kneels(r), rise_part(t, 0.3f, 1), rise_part(t, 0, 0.6f), rise_part(t, 0, 0.8f), rise_part(t, 0.25f, 1));
    } else if (state == balance_rising) {
        return rise_between(rise_kneels(r), rise_stands(r), rise_part(t, 0, 0.7f), rise_part(t, 0.1f, 1), rise_part(t, 0, 0.7f), rise_part(t, 0.35f, 1));
    }
    // its elbows straighten, then its hips go up: its chest is as far up as those have its shoulders over its hips
    const rise_pose lies = rise_lies(r), crawls = rise_crawls(r);
    rise_pose pose = rise_between(lies, crawls, rise_part(t, 0.3f, 1), rise_part(t, 0.4f, 1), 0, 0);
    const float over = float_lerp(lies.high, crawls.high + r->trunk * sinf(crawls.chest), rise_part(t, 0.2f, 0.85f));
    pose.body = pose.chest = asinf(clampf((over - pose.high) / r->trunk, -0.4f, 0.8f));
    return pose;
}

// its box's turn, that far up from lying on its front
static inline float4 rise_turned(const rise_body* r, float body) {
    const float s = sinf(body), c = cosf(body);
    return ik_turn_to(float3_up, float3_forward, float3_add(float3_scale(r->ahead, c), float3_scale(r->up, s)),
        float3_sub(float3_scale(r->ahead, s), float3_scale(r->up, c)));
}

// radians left to roll till its front's down, the way it rolls
static float rise_rolls(const rise_body* r, sbyte side) {
    const float3 front = float4_rotate_float3(r->b->rotation, float3_forward);
    const float left = float3_angle_about(front, float3_scale(r->up, -1), r->ahead) * side;
    return left < -0.5f ? left + 2 * (float) M_PI : left;
}

static float4 rise_rolled_on(const rise_body* r, sbyte side, float by) {
    const float3 front = physics3_flatten(float4_rotate_float3(r->b->rotation, float3_forward), r->ahead);
    return ik_turn_to(float3_up, float3_forward, r->ahead, float3_turn_about(front, r->ahead, by * side));
}

// a leg taken up from where it is, more of it each frame
static void rise_leg_take(ecs* world, const rise_body* r, const rise_leg* leg) {
    const entity thigh = leg->leg.thigh;
    if (zox_getv(thigh, IKWeight) <= 0) {
        zox_setm(thigh, IKTarget, skeleton_now_point(&r->b->now, zox_getv(leg->leg.foot, Position3D)));
        zox_setm(thigh, FootFacing, float4_rotate_float3(r->b->rotation, float3_forward));
        zox_setm(thigh, FootSlide, float3_zero);
    }
    zox_setm(thigh, IKWeight, fminf(1, zox_getv(thigh, IKWeight) + rise_weight_rate * r->b->dt));
}

// its foot in the air, held to its body as it rolls: drawn up or straight
static void rise_leg_roll(ecs* world, const rise_body* r, const rise_leg* leg) {
    const entity thigh = leg->leg.thigh;
    const float length = leg->upper + leg->lower;
    float3 hip;
    float4 hips;
    skeleton_now_bone(world, &r->b->now, r->b->skeleton, thigh, &hip, &hips);
    const float3 down = { 0, -length * (leg->leads ? 0.55f : 0.95f), leg->leads ? length * 0.1f : 0 };
    zox_setm(thigh, IKTarget, float3_add(hip, float4_rotate_float3(r->b->rotation, down)));
    zox_setm(thigh, FootFacing, float4_rotate_float3(r->b->rotation, float3_forward));
    zox_setm(thigh, FootStep, 0.0001f);
}

// its foot from where it is to a place, in a part of its state: there it's down
static void rise_leg_step(ecs* world, const rise_body* r, const rise_leg* leg, float3 to, float3 facing, float from, float till, float lift) {
    const entity thigh = leg->leg.thigh;
    if (r->now <= from || r->was >= till) {
        return;
    }
    const float was = rise_part(r->was, from, till), now = rise_part(r->now, from, till), share = now >= 1 ? 1 : (now - was) / (1 - was);
    const float high = lift * (leg->upper + leg->lower);
    to = float3_add(to, float3_scale(r->up, zox_getv(thigh, FootLift)));
    const float3 on = float3_sub(zox_getv(thigh, IKTarget), float3_scale(r->up, high * sinf(was * (float) M_PI)));
    zox_setm(thigh, IKTarget, float3_add(float3_lerp(on, to, share), float3_scale(r->up, high * sinf(now * (float) M_PI))));
    zox_setm(thigh, FootFacing, float3_normalize(float3_lerp(zox_getv(thigh, FootFacing), facing, share)));
    zox_setm(thigh, FootStep, now >= 1 ? 0 : fmaxf(now, 0.0001f));
    zox_setm(thigh, FootPlant, to);
}

static void rise_legs(ecs* world, const rise_body* r, byte state) {
    const float3 back = float3_add(float3_scale(r->up, -cosf(rise_toes_back)), float3_scale(r->ahead, -sinf(rise_toes_back)));
    const rise_pose crawls = rise_crawls(r);
    for (int i = 0; i < r->count; i++) {
        const rise_leg* leg = &r->legs[i];
        rise_leg_take(world, r, leg);
        // where it'll stand, and where its foot is as it kneels: its shin along the ground, its toes back
        const float3 stands = rise_point(r, leg->rest.x, leg->rest.z, leg->rest.y + r->b->half.y);
        const float ankle = fmaxf(leg->knee, leg->toes * cosf(rise_toes_back)), rises = ankle - leg->knee;
        const float3 kneels = rise_point(r, leg->rest.x, crawls.ahead - sqrtf(fmaxf(0, leg->lower * leg->lower - rises * rises)), ankle);
        if (state == balance_rolling) {
            rise_leg_roll(world, r, leg);
        } else if (state == balance_pressing) {
            rise_leg_step(world, r, leg, kneels, back, leg->leads ? 0.2f : 0.4f, leg->leads ? 0.8f : 1, 0.02f);
        } else if (state == balance_kneeling && leg->leads) {
            rise_leg_step(world, r, leg, stands, r->ahead, 0.05f, 0.6f, rise_step_lift);
        } else if (state == balance_rising && !leg->leads) {
            rise_leg_step(world, r, leg, stands, r->ahead, 0.2f, 0.75f, rise_step_lift);
        }
    }
}

// not by its hands and knees: its feet to where they'll stand, its legs folded till it's up over them
static void rise_legs_unfold(ecs* world, const rise_body* r, float4 stood) {
    for (int i = 0; i < r->count; i++) {
        const entity thigh = r->legs[i].leg.thigh;
        const float3 rest = r->legs[i].rest;
        rise_leg_take(world, r, &r->legs[i]);
        const float3 place = float3_add(float3_add(r->ground, float4_rotate_float3(stood, (float3) { rest.x, rest.y + r->b->half.y, rest.z })),
            float3_scale(r->up, zox_getv(thigh, FootLift)));
        zox_setm(thigh, IKTarget, place);
        zox_setm(thigh, FootPlant, place);
        zox_setm(thigh, FootFacing, float4_rotate_float3(stood, float3_forward));
        zox_setm(thigh, FootStep, 0);
    }
}

// the ground at a hand's place, as it was found last frame (terrains' probe), asked again
static float3 rise_ground(ecs* world, const rise_body* r, const handling_limb* limb, float3 place) {
    if (!zox_has(limb->root, SurfaceProbe)) {
        return place;
    }
    surface_probe* probe = &zox_getm(limb->root, SurfaceProbe)->value;
    const float3 reach = float3_scale(r->up, limb->length * 0.5f);
    const byte found = probe->asks && probe->hit && float3_length(physics3_flatten(float3_sub(probe->point, place), r->up)) < 0.05f;
    const float3 point = probe->point;
    *probe = (surface_probe) { .from = float3_add(place, reach), .to = float3_sub(place, reach), .asks = 1 };
    return found ? point : place;
}

static void rise_hand_to(const rise_body* r, const handling_limb* limb, limb_hold* l, float3 place, float3 out) {
    if (l->state != limb_on && l->state != limb_reaching) {
        *l = (limb_hold) { .state = limb_reaching, .blend = l->blend, .out = out, .palm = handling_to_body(r->b, limb->palm_now),
            .fingers = float3_normalize(float3_add(r->ahead, float3_scale(r->left, limb->right ? -0.7f : 0.7f))) };     // (out a little: a wrist turns no further)
    }
    l->body = 0;
    l->at = place;
    l->out = float3_normalize(float3_lerp(l->out, out, fminf(1, rise_hand_turn * r->b->dt)));
}

// off what it pressed on, down to where its arm hangs
static void rise_hand_let(ecs* world, const handling_body* b, limb_hold* l) {
    if (l->state == limb_on || l->state == limb_reaching) {
        handling_limb_let(world, b, l);
        l->down = 1;
    }
}

static void rise_hands(ecs* world, const rise_body* r, const body_balance* balance) {
    const byte state = balance->state;
    const handling_body* b = r->b;
    const float scale = zox_has(b->skeleton, Scale1) ? zox_getv(b->skeleton, Scale1) : 1;
    for (int i = 0; i < b->count; i++) {
        const handling_limb* limb = &b->limbs[i];
        limb_hold* l = &zox_getm(limb->root, LimbHold)->value;
        const float3 rest = float3_scale(zox_getv(limb->root, BonePosition), scale);
        const byte leads = rest.x * balance->side < 0;
        if (limb->is_head || (state == balance_rolling && !leads)) {
            continue;
        }
        const byte ground = (l->state == limb_on || l->state == limb_reaching) && float3_dot(float3_sub(l->at, r->ground), r->up) < r->legs[0].lower * 0.5f;
        if (state <= balance_pressing) {
            if (l->state != limb_on) {
                // flat beside its chest
                const float wide = fmaxf(fabsf(rest.x) + rise_wide * limb->length, b->half.x);
                rise_hand_to(r, limb, l, rise_ground(world, r, limb, rise_point(r, rest.x < 0 ? -wide : wide, rest.y, 0)), r->up);
            }
        } else if (ground && (state == balance_kneeling ? r->now < rise_knee_from : float3_distance(limb->shoulder, l->at) < limb->length)) {
            // it's there as long as it reaches, over it as it doesn't
            l->state = float3_distance(limb->shoulder, l->at) < limb->length ? l->state : limb_reaching;
        } else if (leads && (state == balance_kneeling || r->now < rise_knee_till)) {
            // then on the knee it gets up over, till that's nearly straight
            const rise_leg* leg = r->legs[0].leads ? &r->legs[0] : &r->legs[1];
            const float3 out = float3_add(float3_scale(r->up, 0.6f), float3_scale(r->ahead, 0.8f));
            l->state = ground ? limb_reaching : l->state;
            const float3 knee = skeleton_now_point(&b->now, zox_getv(leg->leg.calf, Position3D));
            rise_hand_to(r, limb, l, float3_add(knee, float3_scale(out, leg->knee)), out);
        } else {
            rise_hand_let(world, b, l);
        }
    }
}

// a hand on the ground, or got to it: caught under it, it presses from where it is till it's free to go on to its place
static byte rise_hand_down(const rise_body* r, const handling_limb* limb, const limb_hold* l, float time) {
    const float3 off = float3_sub(limb->palm_now, l->at);
    return l->state == limb_on || (l->state == limb_reaching && l->blend >= 1 && float3_dot(off, r->up) < limb->length * rise_hand_high &&
        float3_length(off) < limb->length * (rise_hand_off + rise_hand_gives * time));
}

// how much it goes on by: its hands and its foot where they press, its box where they have it
static byte rise_goes_on(ecs* world, const rise_body* r, const body_balance* balance) {
    const handling_body* b = r->b;
    if (float3_length(physics3_rotation_turn(quaternion_rotate(balance->turns, quaternion_inverse(b->rotation)))) > rise_behind) {
        return 0;
    }
    for (int i = 0; i < b->count && balance->state == balance_pressing && r->was > 0.2f; i++) {
        if (!b->limbs[i].is_head && !rise_hand_down(r, &b->limbs[i], &zox_get(b->limbs[i].root, LimbHold)->value, balance->time)) {
            return 0;
        }
    }
    for (int i = 0; i < r->count && r->was > 0; i++) {
        const entity thigh = r->legs[i].leg.thigh;
        const float3 ankle = skeleton_now_point(&b->now, zox_getv(r->legs[i].leg.foot, Position3D));
        if (zox_getv(thigh, FootStep) <= 0 && float3_distance(ankle, zox_getv(thigh, IKTarget)) > (r->legs[i].upper + r->legs[i].lower) * rise_foot_off) {
            return 0;
        }
    }
    return 1;
}

// its hips where its limbs hold them, off where its box has them
static void rise_held(ecs* world, const rise_body* r, body_balance* balance, const rise_pose* pose, float share) {
    float3 hips = float3_zero;
    for (int i = 0; i < r->count; i++) {
        float3 hip;
        float4 rotation;
        skeleton_now_bone(world, &r->b->now, r->b->skeleton, r->legs[i].leg.thigh, &hip, &rotation);
        hips = float3_add(hips, float3_scale(hip, 1.0f / r->count));
    }
    const float3 lies = float3_scale(r->up, -rise_drop(world, r->b));
    balance->held = float3_lerp(lies, float3_sub(rise_point(r, 0, pose->ahead, pose->high), hips), share);
}

static void rise_run(ecs* world, const BoneLinks* bones, const handling_body* b, body_balance* balance) {
    rise_body r;
    rise_body_get(world, b, bones, balance, &r);
    const byte state = balance->state;
    if (!balance->side) {
        const float3 up = float4_rotate_float3(b->rotation, float3_up);
        const float4 stood = quaternion_rotate(quaternion_from_to(up, r.up), b->rotation);
        const float left = acosf(clampf(float3_dot(up, r.up), -1, 1));
        balance->turns = quaternion_normalize2(quaternion_slerp(b->rotation, stood, left > rise_unfold ? rise_unfold / left : 1));
        balance->done = left < 0.1f;
        rise_legs_unfold(world, &r, stood);
        return;
    }
    if (state == balance_rolling) {
        const float left = rise_rolls(&r, balance->side);
        balance->turns = rise_rolled_on(&r, balance->side, fminf(left, rise_roll_step * fminf(1, balance->time / rise_roll_ease)));
        balance->done = left < rise_rolled;
        rise_legs(world, &r, state);
        rise_hands(world, &r, balance);
        return;
    }
    const float time = state == balance_pressing ? rise_press_time : state == balance_kneeling ? rise_kneel_time : rise_up_time;
    r.now = fminf(1, r.was + (rise_goes_on(world, &r, balance) ? b->dt / time : 0));
    const rise_pose pose = rise_pose_now(&r, state);
    rise_held(world, &r, balance, &pose, state == balance_pressing ? rise_part(r.now, 0, 0.3f) : 1);
    balance->turns = rise_turned(&r, pose.body);
    // its chest over that by its lean (skeleton_motion_lean), its own front the way
    balance->lean = float3_scale(float4_rotate_float3(b->rotation, float3_forward), tanf(clampf(pose.body - pose.chest, 0, 1.2f)));
    balance->done = r.now;
    rise_legs(world, &r, state);
    rise_hands(world, &r, balance);
}

// its skeleton off where its box lies (its place is set each frame before this, as for FeetDrop)
static void rise_hold_up(ecs* world, entity skeleton, const handling_body* b, float3 held) {
    const entity root = zox_get_child_by_id(world, skeleton, zox_id(Bone));
    if (zox_valid(root)) {
        const float scale = zox_has(skeleton, Scale1) ? zox_getv(skeleton, Scale1) : 1;
        LocalPosition3D* local = zox_getm(root, LocalPosition3D);
        local->value = float3_add(local->value, float3_scale(float4_rotate_float3(quaternion_inverse(b->rotation), held), 1 / scale));
    }
}

void body_rise_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(BoneLinks);
    zox_sys_out(Balance);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(BoneLinks, bones);
        zox_sys_o(Balance, balances);
        body_balance* balance = &balances->value;
        const byte rises = balance_rises(balance->state);
        const byte lies = balance->state >= balance_falling && balance->state < balance_turning;
        if (!lies && float3_equals(balance->held, float3_zero)) {
            continue;
        }
        handling_body b = { 0 };
        handling_body_get(world, e, bones, &b);
        if (!b.owner || !(b.dt > 0)) {
            continue;
        }
        if (!rises || balance->state == balance_rolling || !balance->side) {
            const float3 on = float3_scale(b.ways.up, lies ? -rise_drop(world, &b) : 0);
            balance->held = float3_lerp(on, balance->held, expf(-rise_held_rate * b.dt));
            balance->held = float3_distance(balance->held, on) < 0.0005f ? on : balance->held;
        }
        if (rises) {
            rise_run(world, bones, &b, balance);
        }
        rise_hold_up(world, e, &b, balance->held);
    }
    zox_sys_on_end();
} zoxd_system(body_rise_system);
