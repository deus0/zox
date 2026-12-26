// Two that stand: each upright and round, so turning on the spot pushes nobody. They meet side to side, or one on the other's
//  head, with one push between their middles
//  - all but dead ahead of each other it leans to the side they slide by (each its right, sliding by neither): they slip past
//  - where there's no room to: both walking into each other, one gives way, it stops walking and is walked out. A
//    player never does, of two others the lighter
//  - as hard as crowd_press: what a walker is short of then is lost under its feet (loose_crowd_stop)
static inline float loose_round(const loose_body* b) {
    return (b->box.half.x + b->box.half.z) * 0.5f;
}

static byte loose_crowd_find(const loose_body* a, const loose_body* b, const float dt, loose_contact* c) {
    if (!a->meets || !b->meets) {
        return 0;
    }
    const float3 off = float3_sub(a->box.centre, b->box.centre);
    const float high = float3_dot(off, a->up);
    const float3 flat = physics3_flatten(off, a->up);
    const float wide = float3_length(flat);
    const float beside = wide - loose_round(a) - loose_round(b);
    const float above = fabsf(high) - obb_reach(&a->box, a->up) - obb_reach(&b->box, a->up);
    if (beside > 0 && above > 0) {
        return 0;
    }
    const byte stands_on = above > beside;
    const float gap = stands_on ? above : beside;
    c->normal = stands_on ? float3_scale(a->up, high < 0 ? -1 : 1) :
        wide > 0.001f ? float3_scale(flat, 1 / wide) : float4_rotate_float3(a->rotation, float3_right);
    const float3 goes = float3_sub(a->velocity, b->velocity);
    const float closes = -float3_dot(goes, c->normal);
    if (gap > fmaxf(0, closes * dt)) {
        return 0;
    }
    if (!stands_on && closes > 0.1f) {
        const float3 slides = physics3_flatten(float3_add(goes, float3_scale(c->normal, closes)), a->up);
        const float past = float3_length(slides) / closes;
        const float3 side = past > 0.1f ? slides : float3_cross(a->up, c->normal);
        const float lean = crowd_lean * fmaxf(0, 1 - past / crowd_lean_past);
        c->normal = float3_normalize(float3_add(c->normal, float3_scale(float3_normalize(side), lean)));
    }
    c->count = 1;
    c->points[0] = float3_sub(a->box.centre, float3_scale(off, 0.5f));
    c->out[0] = gap > 0 ? -gap / dt : fminf(fmaxf(0, -gap - loose_contact_slop) * fminf(crowd_out, 1 / dt), loose_contact_fastest);
    c->pressed[0] = 0;
    c->gripped[0] = float3_zero;
    c->grip = 0;
    c->most = stands_on ? 0 : crowd_press * fminf(a->mass, b->mass) * dt;
    return 1;
}

static inline byte loose_gives_way(const loose_body* a, const loose_body* b) {
    return a->player || b->player ? b->player && !a->player : a->mass != b->mass ? a->mass < b->mass : a->e < b->e;
}

// both walk into each other: the walk of the one that gives way is taken off it
static void loose_crowd_way(const loose_contact* c, loose_body* bodies, const float dt) {
    loose_body* a = &bodies[c->a];
    loose_body* b = &bodies[c->b];
    const float in_a = -float3_dot(a->drive, c->normal), in_b = float3_dot(b->drive, c->normal);
    if (!c->most || in_a < crowd_drive * dt || in_b < crowd_drive * dt || (a->player && b->player)) {
        return;
    }
    loose_body* e = loose_gives_way(a, b) ? a : b;
    const float3 lost = float3_scale(physics3_flatten(e->drive, e->up), -1);     // all of it: walking on aslant, it wedged itself between a wall and the other
    e->drive = float3_add(e->drive, lost);
    loose_push(e, float3_zero, float3_scale(lost, e->mass), 1);
}

// pushing as hard as they may they'd still go into each other: each is stopped by its share of the way in
static void loose_crowd_stop(const loose_contact* c, loose_body* bodies) {
    loose_body* a = &bodies[c->a];
    loose_body* b = &bodies[c->b];
    const float in_a = fmaxf(0, -float3_dot(a->velocity, c->normal)), in_b = fmaxf(0, float3_dot(b->velocity, c->normal));
    const float in = in_a + in_b;
    const float lost = fminf(in, c->out[0] - float3_dot(float3_sub(a->velocity, b->velocity), c->normal));
    if (c->most && in > 0 && lost > 0) {
        loose_push(a, float3_zero, float3_scale(c->normal, lost * in_a / in * a->mass), 1);
        loose_push(b, float3_zero, float3_scale(c->normal, -lost * in_b / in * b->mass), 1);
    }
}
