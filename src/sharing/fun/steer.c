// A copy goes to where its owner's is: on by what it was last told, and what it's off by closed as it goes
#define share_steer_rate 8.0f               // of what it's off by, a second
#define share_steer_speed 24.0f             // metres a second, at the most
#define share_steer_push 40.0f              // metres a second squared: less than what its balance takes for a shove (bones/sys/balance.c)
#define share_steer_push_most 1.1f          // and in a frame, metres a second: a slow frame's isn't one either
#define share_steer_far 16.0f               // further off it's put there: it was, there
#define share_steer_far_walks 3.0f          // and one that walks itself, which goes no faster than it can: a shut door is in its way, open there
#define share_steer_floor 1.5f              // metres off in height on the ground as it's told: it's on another floor
#define share_steer_there 0.005f            // at rest it's put exactly there from this close
#define share_steer_turned 0.01f            // and just as it's turned from this
#define share_steer_rest_seconds 1.0        // or after this long: something here is in its way

void share_steer_rest(ecs* world, entity root, float3 place, float4 rotation) {
    zox_set(root, SteerTo, { { .told = { .place = place, .facing = share_facing_of(rotation), .has = share_has_height },
        .when = zox_current_time, .rotation = rotation, .rest = 1 } });
}

typedef struct {
    float3 velocity;        // what it's to go by now
    float3 off;             // from where it is to where it's to be
    byte put;               // it's to be put there
} share_steering;

share_steering share_steer_by(ecs* world, entity e, const share_steer* to, float3 place, double now) {
    const double since = now - to->when;
    share_steering by = { .off = share_off(world, e, share_guess(&to->told, since), place) };
    const float off = float3_length(by.off);
    const byte floors = !to->rest && to->told.has & share_has_height && !(to->told.has & share_in_air) && since < 1.0 / share_moves_rate;
    by.put = off > (zox_has(e, WalksItself) ? share_steer_far_walks : share_steer_far) || (floors && fabsf(by.off.y) > share_steer_floor) ||
        (to->rest && off && (off < share_steer_there || since > share_steer_rest_seconds));
    by.velocity = float3_add(since < share_guess_seconds ? to->told.velocity : float3_zero, float3_scale(by.off, by.put ? 0 : share_steer_rate));
    const float speed = float3_length(by.velocity);
    by.velocity = speed > share_steer_speed ? float3_scale(by.velocity, share_steer_speed / speed) : by.velocity;
    return by;
}

static float3 share_steer_place(const share_steer* to, float3 place, float3 off) {
    return to->rest ? to->told.place : float3_add(place, off);      // just there: a sum would be a bit off
}

// the push that has its speed there this frame, its drag and its gravity counted (physics/fun)
//  - on the ground its height is the ground's
static float3 share_steer_force(ecs* world, entity e, const share_steer* to, share_steering by, float3 velocity) {
    const physics_step step = physics3_body_step(world, e);
    if (step.g <= 0) {
        return float3_zero;
    }
    float3 push = float3_scale(float3_sub(by.velocity, float3_scale(velocity, step.keep)), 1 / step.g);
    if (zox_has(e, WalksItself) && !(by.put && to->rest)) {      // put where it rests it's stopped too, or it slides off again
        push.x = push.z = 0;
    }
    const byte air = to->told.has & share_in_air || (to->rest && share_is_in_air(world, e));
    const byte falls = zox_has(e, Gravity3D) && !zox_has(e, DisableGravity);
    if (!air || zox_has(e, HeightItself)) {
        push.y = 0;
    } else if (falls) {
        push = float3_sub(push, zox_getv(e, Gravity3D));
    }
    const float strength = float3_length(push);
    const float most = fminf(share_steer_push, share_steer_push_most / (float) zox_delta_time);
    return strength > most ? float3_scale(push, most / strength) : push;
}

static void share_steer_turn(ecs* world, entity e, const share_steer* to) {
    if (!zox_has(e, Rotation3D) || !share_is_often(world, zox_id(Rotation3D))) {
        return;
    }
    const float4 last = zox_getv(e, Rotation3D);
    const float left = share_angle(to->told.facing - share_facing_of(last));
    const byte put = to->rest && (fabsf(left) < share_steer_turned || zox_current_time - to->when > share_steer_rest_seconds);
    const float4 rotation = put ? to->rotation : last;
    if (put) {
        zox_setm(e, Rotation3D, rotation);
    }
    if (zox_has(e, WalksItself)) {
        return;
    }
    if (zox_has(e, Alpha3D) && zox_has(e, Omega3D)) {
        const float3 up = physics3_up(zox_has(e, Gravity3D) ? zox_getv(e, Gravity3D) : float3_zero);
        physics3_face(rotation, zox_getm(e, Alpha3D), zox_getv(e, Omega3D), share_way(to->told.facing), up);
        return;
    }
    const float turn = put ? 0 : left * fminf(1, share_steer_rate * (float) zox_delta_time);
    zox_setm(e, Rotation3D, quaternion_rotate(quaternion_from_axis_angle((float3) { 0, 1, 0 }, turn), rotation));
}
