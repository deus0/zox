// One that stands on its own feet (StandsOnFeet, a near body): what they press on the ground is all that moves and holds it
//  (GroundPush3D, written here alone). For now an npc's, a player's goes by balance_tip (sys/balance.c)
//  - it's a pendulum on its feet, and no number beside its body: its middle is where its body is, its feet where they're planted.
//    Pressing on one side of its middle the ground pushes it to the other, harder the further off (gravity / its height)
//  - how fast it means to go (means) is what its legs make of its move's push (MovePush3D), as hard as they reach. All else it goes at is a
//    shove's, and that has to be caught: it presses past where it would come to rest, as far as its feet stretch, and past those
//    they step there (reach: ik/sys/feet.c)
//  - a little it didn't ask for, a step up or a brush past someone, it goes along with. Stopped by a wall its feet stop too, all but a
//    share of a hard one
//  - a foot holds no more sideways than its ground's grip (FootGrip) of what it carries. Past that it slides (FootSlide), away from where
//    it was pushing, and its body gets what the ground still gave
//  - over further than its leg can stand it up from, or quicker than its feet come round under it: it falls
#define stand_walk_reach 0.9f       // of its leg's length its middle may lead its foot to speed it up
#define stand_feels 0.05f           // metres a second: less it doesn't mean isn't corrected step by step
#define stand_over 1.0f             // of its leg's length past its feet its middle is over
#define stand_slide_push 2.0f       // what's left of a slipping foot's push speeds it by that much more than it would a body
#define stand_flight 0.35f          // seconds with no foot down it's still running, not off them
#define stand_place_rate 12.0f      // a second: its standing place is all but there in a quarter of one

// of its planted feet, how much of it each carries as it presses at a point
static void stand_shares(const balance_support* s, float2 press, float* shares) {
    float all = 0;
    for (byte i = 0; i < s->legs; i++) {
        const float2 off = float2_sub(s->feet[i], press);
        shares[i] = 1 / (off.x * off.x + off.y * off.y + s->foot * s->foot);
        all += shares[i];
    }
    for (byte i = 0; i < s->legs; i++) {
        shares[i] /= all;
    }
}

// what of a change it didn't ask for it takes for a shove, the rest it goes along with
static float3 stand_shoved(float3 was, float3 change) {
    const float hard = float3_length(change), had = float3_length(was);
    if (hard < balance_shove_least) {
        return float3_zero;
    }
    const float against = had > 0.01f ? -float3_dot(change, was) / had : 0;
    if (against > hard * 0.7f && against <= had * 1.05f) {
        // stopped, not thrown back
        const float share = clampf((had - balance_stopped_from) / (balance_stopped_full - balance_stopped_from), 0, 1);
        return float3_scale(change, balance_stopped_share * share);
    }
    return change;
}

// let go of: the ground has it as any body
void stand_off(ecs* world, entity owner, body_balance* b, float3 velocity) {
    if (zox_has(owner, GroundPush3D)) {
        zox_setm(owner, GroundPush3D, ((ground_push) { .means = velocity }));
    }
    b->means = b->expected = velocity;
}

// where it's stood by its feet, from its body: the way they've gone as far as the last of them has, none of a step too far that it
//  takes back
static float2 stand_middle(const balance_support* s) {
    float2 middle = float2_zero;
    for (byte i = 0; i < s->legs_all; i++) {
        middle = float2_add(middle, float2_multiply_float(s->offs[i], 1.0f / s->legs_all));
    }
    const float length = float2_length(middle);
    float least = length;
    for (byte i = 0; i < s->legs_all; i++) {
        least = fminf(least, float2_dot(s->offs[i], middle) / fmaxf(length, 1e-6f));
    }
    return float2_multiply_float(middle, fmaxf(0, least) / fmaxf(length, 1e-6f));
}

// its standing place goes as fast as it means to, and eases to where its feet would have it (off: from its body's place)
void stand_goes(ecs* world, entity owner, body_balance* b, float3 off, float dt) {
    const float3 to = float3_add(zox_getv(owner, Position3D), off);
    b->place = float3_add(float3_lerp(b->place, to, 1 - expf(-stand_place_rate * dt)), float3_scale(b->means, dt));
}

// where a character stands, for a view that doesn't sway with its body: straight over its feet. Its body's place if it isn't on
//  its own feet, and once it's put somewhere else
float3 stand_place(ecs* world, entity character) {
    const float3 at = zox_getv(character, Position3D);
    const float3 up = zox_has(character, Gravity3D) ? physics3_up(zox_getv(character, Gravity3D)) : float3_up;
    const entity skeleton = get_skeleton(world, character);
    if (!zox_has(character, GroundPush3D) || !zox_valid(skeleton) || !zox_has(skeleton, Balance) || !zox_get(skeleton, Balance)->value.known) {
        return at;
    }
    const float3 off = physics3_flatten(float3_sub(zox_get(skeleton, Balance)->value.place, at), up);
    return float3_length(off) > zox_getv(character, Bounds3D).y * 2 ? at : float3_add(at, off);
}

// its feet slide on by what they slipped, slowed by their ground
static void stand_slide(ecs* world, const balance_support* s, const float* shares, float2 push, float held, float dt) {
    const float asked = float2_length(push);
    for (byte i = 0; i < s->legs; i++) {
        const entity thigh = s->thighs[i];
        const float grip = zox_getv(thigh, FootGrip) * s->gravity;
        float3 slide = zox_getv(thigh, FootSlide);
        if (asked > held) {
            slide = float3_add(slide, balance_world(s, float2_multiply_float(push, -(asked - held) / asked * stand_slide_push * shares[i] * s->legs * dt)));
        } else {
            const float speed = float3_length(slide);
            slide = speed > grip * dt ? float3_scale(slide, 1 - grip * dt / speed) : float3_zero;
        }
        zox_setm(thigh, FootSlide, slide);
    }
}

// what its feet do this frame: its push, where they're to step, how far over it is. If it's past catching
byte balance_stand(ecs* world, entity owner, body_balance* b, balance_support* s, byte walking, float dt) {
    const float3 velocity = physics3_flatten(zox_getv(owner, Velocity3D), s->up);
    // what it goes at that it didn't mean
    const float3 change = float3_sub(velocity, physics3_flatten(b->expected, s->up));
    const float3 shoved = stand_shoved(physics3_flatten(b->expected, s->up), change);
    b->means = physics3_flatten(float3_add(b->means, float3_sub(change, shoved)), s->up);
    const float rate = sqrtf(s->gravity / s->height);
    // its walk: its move's push and its drag as any body's, no harder than its leg reaches
    const physics_step walk = physics_step_new(physics3_drag(1, physics3_grip(world, owner)), dt);
    const float3 went = b->means;
    const float3 asks = zox_has(owner, MovePush3D) ? zox_getv(owner, MovePush3D) : float3_zero;
    float3 speeds = float3_scale(float3_sub(float3_add(float3_scale(went, walk.keep), float3_scale(asks, walk.g)), went), 1 / dt);
    const float most = rate * rate * s->leg * stand_walk_reach, hard = float3_length(speeds);
    speeds = hard > most ? float3_scale(speeds, most / hard) : speeds;
    speeds = s->legs ? speeds : float3_zero;    // in the air it goes as it does
    b->means = float3_add(went, float3_scale(speeds, dt));
    // its middle over its feet
    const float2 over = balance_flat(s, float3_sub(velocity, went));
    b->flight = s->legs ? 0 : b->flight + dt;
    float2 press = float2_zero, pushes = balance_flat(s, speeds);
    float2 feet[balance_points_max];
    byte points = 0;
    for (byte i = 0; i < s->legs; i++) {
        feet[points++] = s->feet[i];
    }
    const byte calm = float2_length(over) < stand_feels;
    const byte strolls = walking && float2_length(over) < balance_shove_least;      // as it means to
    float slipping = 0;
    float shares[balance_points_max] = { 0 };
    if (points) {
        for (byte i = 0; i < s->legs; i++) {
            // walking, each foot takes its turn to carry it, ahead of it as it lands and behind as it leaves
            slipping = walking ? fmaxf(slipping, float2_length(s->feet[i]) / s->height - zox_getv(s->thighs[i], FootGrip)) : 0;
        }
        // walking as it means to its next step is always on its way: it's as good as standing under itself
        if (strolls && slipping <= 0) {
            feet[points++] = float2_zero;
        }
        const float2 rests = float2_multiply_float(over, 1 / rate);
        const float2 stand = float2_closest_in_hull(float2_zero, feet, points, s->foot);
        press = float2_closest_in_hull(float2_add(rests, float2_multiply_float(float2_sub(rests, stand), balance_correct)), feet, points, s->foot);
        // the pendulum exactly, pressing there all frame: any frame rate goes the same way
        const float2 then = float2_sub(float2_multiply_float(over, coshf(rate * dt)), float2_multiply_float(press, rate * sinhf(rate * dt)));
        pushes = float2_add(pushes, float2_multiply_float(float2_sub(then, over), 1 / dt));
        stand_shares(s, press, shares);
        float held = 0;
        for (byte i = 0; i < s->legs; i++) {
            held += shares[i] * zox_getv(s->thighs[i], FootGrip) * s->gravity;
        }
        stand_slide(world, s, shares, pushes, held, dt);
        const float asked = float2_length(pushes);
        pushes = asked > held ? float2_multiply_float(pushes, held / asked) : pushes;
    }
    const float3 push = points ? balance_world(s, pushes) : float3_zero;
    b->expected = float3_add(velocity, float3_scale(push, dt));
    zox_setm(owner, GroundPush3D, ((ground_push) { .push = push, .means = b->means, .holds = points || b->flight < stand_flight }));
    // where it will be by the time a foot is there
    const float time = s->stepping ? s->lands : stand_catch_time;
    const float2 rests = float2_multiply_float(over, 1 / rate), held = float2_closest_in_hull(rests, feet, points, s->foot);
    const float missed = points ? float2_distance(rests, held) : float2_length(rests);
    float2 reach = float2_zero;
    const byte catches = !calm && missed > 0.001f;
    if (catches) {
        const float grows = expf(rate * time);
        const float2 lands = float2_add(press, float2_multiply_float(float2_sub(rests, press), grows));
        const float2 goes = float2_add(press, float2_sub(float2_multiply_float(over, sinhf(rate * time) / rate), float2_multiply_float(press, coshf(rate * time))));
        float2 out = float2_sub(lands, goes);
        const float far_out = float2_length(out), furthest = s->leg * balance_reach_most;
        out = far_out > furthest ? float2_multiply_float(out, furthest / far_out) : out;
        reach = float2_sub(float2_add(goes, out), float2_multiply_float(over, time));     // (its feet add how far its body goes)
    }
    b->reach = balance_world(s, reach);
    b->catching = catches;
    // over its feet, as it's seen
    float2 middle = float2_zero;
    for (byte i = 0; i < s->legs; i++) {
        middle = float2_add(middle, float2_multiply_float(s->feet[i], 1.0f / s->legs));
    }
    stand_goes(world, owner, b, strolls ? float3_zero : balance_world(s, stand_middle(s)), dt);
    b->tip = balance_world(s, points ? float2_multiply_float(middle, -1) : float2_zero);
    b->tipping = balance_world(s, over);
    b->shove = float3_zero;
    const float past = points ? float2_length(float2_closest_in_hull(float2_zero, s->feet, s->legs, s->foot)) : 0;
    float3 lean = calm ? float3_zero : float3_scale(b->tip, 1 / s->height);
    const float leaned = float3_length(lean);
    lean = leaned > balance_lean_most ? float3_scale(lean, balance_lean_most / leaned) : lean;
    b->lean = float3_lerp(b->lean, lean, 1 - expf(-balance_brace_rate * dt));
    const float unsteady = calm ? 0 : clampf((missed + past * 0.5f) / (s->leg * 0.35f), 0, 1);
    b->brace = fmaxf(b->brace, float_lerp(b->brace, unsteady, 1 - expf(-balance_brace_rate * dt)));
    if (b->state == balance_steady && catches) {
        b->state = balance_unsteady;
        b->time = 0;
    } else if (b->state == balance_unsteady && calm) {
        b->state = balance_steady;
        b->time = 0;
    }
    // a step takes as long however far, and in it the foot it stands on goes from as far ahead of it as it reaches to as far behind
    const float quickest = s->leg * balance_reach_most * 2 / stand_catch_time;
    return past > s->leg * stand_over || b->flight >= stand_flight || float2_length(over) > quickest;
}
