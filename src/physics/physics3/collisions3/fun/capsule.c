// a capsule moved on what it stands on (collider_ground3: heights, solid boxes): its frame's move redone in steps of its
//  radius when longer, pushed out up to 3 times a step, no speed left into what it hit, on the ground if that's 45 degrees or less
static void physics3_clip_into(float3* vector, float3 normal) {
    const float into = float3_dot(*vector, normal);
    if (into < 0) {
        *vector = float3_sub(*vector, float3_scale(normal, into));
    }
}

static byte physics3_resolve_capsule(const collider_ground3* ground, float radius, float half_axis, float3* centre,
    float3* velocity, float3* step, float3* support) {
    const float walkable_y = 0.70710677f;
    const float3 axis = { 0, half_axis, 0 };
    byte grounded = 0;
    for (int i = 0; i < 3; i++) {
        float3 push, normal;
        if (!collider_ground3_push(ground, float3_sub(*centre, axis),
            float3_add(*centre, axis), radius, &push, &normal)) {
            break;
        }
        *centre = float3_add(*centre, push);
        physics3_clip_into(velocity, normal);
        physics3_clip_into(step, normal);
        if (normal.y >= walkable_y) {
            grounded = 1;
            *support = normal;
        }
    }
    const collider_heights3 grid = ground->heights;
    if (!grid.heights) {
        return grounded;
    }
    const float surface = collider_height_at(grid.heights, grid.cells, grid.size, centre->x, centre->z);
    const float bottom = centre->y - half_axis - radius;
    if (bottom < surface) {
        centre->y += surface - bottom;
        const float3 normal = collider_height_normal(grid.heights, grid.cells, grid.size, centre->x, centre->z);
        physics3_clip_into(velocity, normal);
        physics3_clip_into(step, normal);
        if (normal.y >= walkable_y) {
            grounded = 1;
            *support = normal;
        }
    }
    return grounded;
}

byte physics3_move_capsule(const collider_ground3* ground, float radius, float half_axis, float dt,
    float3* centre, float3* velocity, float3* support) {
    const float3 move = float3_scale(*velocity, dt);
    const float distance = float3_length(move);
    float3 step = float3_zero;
    byte grounded = 0;
    if (distance > radius) {
        const int steps = (int) ceilf(distance / radius);
        step = float3_scale(move, 1.0f / steps);
        *centre = float3_sub(*centre, move);
        for (int i = 0; i < steps; i++) {
            *centre = float3_add(*centre, step);
            grounded = physics3_resolve_capsule(ground, radius, half_axis, centre, velocity, &step, support);
        }
    } else {
        grounded = physics3_resolve_capsule(ground, radius, half_axis, centre, velocity, &step, support);
    }
    return grounded;
}

// Static friction on walkable ground: what gravity did along the slope this frame is taken back, its speed (g of the
//  frame's step) and how far that moved it (h), else it crept down
void physics3_hold_slope(float3* centre, float3* velocity, float3 gravity, float3 support, byte was_grounded, float dt) {
    const physics_step drag = physics_step_new(was_grounded ? ground_friction3 : air_friction3, dt);
    const float3 tangent = float3_sub(gravity, float3_scale(support, float3_dot(gravity, support)));
    *velocity = float3_sub(*velocity, float3_scale(tangent, drag.g));
    *centre = float3_sub(*centre, float3_scale(tangent, drag.h));
}

typedef struct {
    float radius;
    float height;       // all of it, its round ends in it
    float3 offset;      // its middle off its body's place
} physics3_capsule;

// a body's capsule (spawn_capsule_collider), 0 if it has none it can use
byte physics3_capsule_of(ecs* world, entity e, physics3_capsule* capsule) {
    // Non-fragmenting links are read on the entity.
    const entity collider = zox_get_link(world, e, ColliderLink);
    if (!zox_valid(collider)) {
        return 0;
    }
    const RadiusFloat* radius = zox_get(collider, RadiusFloat);
    const HeightFloat* height = zox_get(collider, HeightFloat);
    const LocalPosition3D* offset = zox_get(collider, LocalPosition3D);
    if (!radius || !height || !offset) {
        return 0;
    }
    *capsule = (physics3_capsule) { radius->value, height->value, offset->value };
    return capsule->radius > 0 && capsule->height >= 2 * capsule->radius;
}

// a body's frame on what it stands on, whoever gathered it: moved, held on a slope
void physics3_capsule_frame(ecs* world, entity e, const collider_ground3* ground, const physics3_capsule* capsule,
    float dt, float3* position, float3* velocity, byte* grounded) {
    float3 centre = float3_add(float3_sub(*position, ground->origin), capsule->offset);
    const float body_dt = dt > 0 && zox_has(e, ClockDelta) ? zox_getv(e, ClockDelta) : dt;
    const byte was_grounded = *grounded;
    float3 support;
    *grounded = physics3_move_capsule(ground, capsule->radius, capsule->height * 0.5f - capsule->radius, body_dt, &centre, velocity, &support);
    if (*grounded && zox_has(e, Frictioned) && zox_has(e, Acceleration3D) && zox_has(e, Gravity3D) && !zox_has(e, DisableGravity)) {
        physics3_hold_slope(&centre, velocity, zox_getv(e, Gravity3D), support, was_grounded, body_dt);
    }
    *position = float3_add(float3_sub(centre, capsule->offset), ground->origin);
}
