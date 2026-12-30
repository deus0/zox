// linear drag of Frictioned 2D entities, velocity decays as e^(-friction2D t), see physics/fun
float friction2D = 8.0f;

// keeps an angle within (-2pi, 2pi) without changing its direction
static inline float physics2_wrap_angle(float angle) {
    const float turn = (float) (2 * M_PI);
    if (angle >= turn || angle <= -turn) {
        angle = fmodf(angle, turn);
    }
    return angle;
}

// a body's answer to where a sweep stopped it (colliders2): no speed left into what it hit, on the ground if it isn't
//  rising off it
static inline void physics2_land(Velocity2D* velocity, Grounded* grounded, byte2 hit, byte stands) {
    velocity->value.x = hit.x ? 0 : velocity->value.x;
    velocity->value.y = hit.y ? 0 : velocity->value.y;
    grounded->value = stands && velocity->value.y <= 0 ? ground_state_grounded : ground_state_air;
}

// a change of a body's speed all at once (a hit's), as the force that gives it in the frame's step (physics3_kick)
static inline void physics2_kick(ecs* world, entity e, float2 dv) {
    const physics_step step = physics_step_new(zox_has(e, Frictioned) ? friction2D : 0, (float) zox_delta_time);
    if (!zox_has(e, Acceleration2D) || step.g <= 0) {
        return;
    }
    Acceleration2D* acceleration = zox_getm(e, Acceleration2D);
    acceleration->value.x += dv.x / step.g;
    acceleration->value.y += dv.y / step.g;
}
