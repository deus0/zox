// a capsule moved on what it stands on (collider_ground3: heights, solid boxes): its frame's move redone in steps of its
//  radius when longer, pushed out up to 3 times a step, no speed left into what it hit, on the ground if that's no steeper than it can walk (capsule_walkable_y)
//  - one that walks (physics3_walks) goes the way it's pushed whatever way the ground slopes: ground it can stand on only lifts it,
//    straight up, its speed across the ground its own. Pushed out along the slope's normal, each step up went a little down
//    its side: 5 degrees off across 25 (tst poly_ways)
//    Its weight never slides it down: only what's too steep to stand on does
//  - and it stays on the ground it walks over: over a crest it's kept down to it (physics3_stay_down)
#define capsule_leaves 1.0f         // metres a second up off its ground: it's jumped or been thrown, not walked over a crest
static void physics3_clip_into(float3* vector, float3 normal) {
    const float into = float3_dot(*vector, normal);
    if (into < 0) {
        *vector = float3_sub(*vector, float3_scale(normal, into));
    }
}

// how fast one going across a slope goes up with it
static inline float physics3_climbs(float3 velocity, float3 normal) {
    return -(normal.x * velocity.x + normal.z * velocity.z) / normal.y;
}

// no speed left into ground it can stand on: up along it, one that only falls onto it stops
static inline void physics3_climb(float3* vector, float3 normal) {
    vector->y = fmaxf(vector->y, physics3_climbs(*vector, normal));
}

static byte physics3_resolve_capsule(const collider_ground3* ground, float radius, float half_axis, byte walks, float3* centre,
    float3* velocity, float3* step) {
    const float3 axis = { 0, half_axis, 0 };
    byte grounded = 0;
    for (int i = 0; i < 3; i++) {
        float3 push, normal;
        if (!collider_ground3_push(ground, float3_sub(*centre, axis),
            float3_add(*centre, axis), radius, &push, &normal)) {
            break;
        }
        const byte stands = normal.y >= capsule_walkable_y;
        if (walks && stands) {
            centre->y += float3_length(push) / normal.y;
            physics3_climb(velocity, normal);
            physics3_climb(step, normal);
        } else {
            *centre = float3_add(*centre, push);
            physics3_clip_into(velocity, normal);
            physics3_clip_into(step, normal);
        }
        grounded |= stands;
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
        const byte stands = normal.y >= capsule_walkable_y;
        if (walks && stands) {
            physics3_climb(velocity, normal);
            physics3_climb(step, normal);
        } else {
            physics3_clip_into(velocity, normal);
            physics3_clip_into(step, normal);
        }
        grounded |= stands;
    }
    return grounded;
}

// one that walked off the ground this frame, not jumped or thrown off it, put down on it again if it's as near as a slope it could
//  walk down goes in a frame; past that it falls. Smooth land's alone, a box has edges to step off
//  - from: where it was. The ground it was going up is that under it, its front or its back: a round end climbs before its middle
//    does, and after
static byte physics3_stay_down(const collider_ground3* ground, float radius, float half_axis, float dt, float3 from, float3* centre, float3* velocity) {
    const collider_heights3 grid = ground->heights;
    if (!grid.heights) {
        return 0;
    }
    const float speed = sqrtf(velocity->x * velocity->x + velocity->z * velocity->z);
    const float reach = speed > 0 ? radius / speed : 0;
    const float3 left = collider_height_normal(grid.heights, grid.cells, grid.size, from.x, from.z);
    const float3 front = collider_height_normal(grid.heights, grid.cells, grid.size, from.x + velocity->x * reach, from.z + velocity->z * reach);
    const float3 back = collider_height_normal(grid.heights, grid.cells, grid.size, from.x - velocity->x * reach, from.z - velocity->z * reach);
    // (setting off downhill it isn't going down yet: it only leaves going up)
    const float climbs = fmaxf(fmaxf(0, physics3_climbs(*velocity, left)), fmaxf(physics3_climbs(*velocity, front), physics3_climbs(*velocity, back)));
    const float3 normal = collider_height_normal(grid.heights, grid.cells, grid.size, centre->x, centre->z);
    if (normal.y < capsule_walkable_y || left.y < capsule_walkable_y || velocity->y > climbs + capsule_leaves) {
        return 0;
    }
    const float surface = collider_height_at(grid.heights, grid.cells, grid.size, centre->x, centre->z);
    const float gap = centre->y - half_axis - radius / normal.y - surface;
    const float most = speed * dt * 1.5f + radius * 0.05f;
    if (gap > most) {
        return 0;
    }
    centre->y -= fmaxf(0, gap);
    velocity->y = physics3_climbs(*velocity, normal);
    float3 step = float3_zero;
    physics3_resolve_capsule(ground, radius, half_axis, 1, centre, velocity, &step);
    return 1;
}

// met: it stood on something on its way, if not at its end (met in one step, the next goes along it and meets nothing)
byte physics3_move_capsule(const collider_ground3* ground, float radius, float half_axis, byte walks, float dt, byte* met,
    float3* centre, float3* velocity) {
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
            grounded = physics3_resolve_capsule(ground, radius, half_axis, walks, centre, velocity, &step);
            *met |= grounded;
        }
    } else {
        grounded = physics3_resolve_capsule(ground, radius, half_axis, walks, centre, velocity, &step);
    }
    return grounded;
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

// one that holds itself on a slope and walks over it: it has the ground's drag, its own pushes and a weight
static inline byte physics3_walks(ecs* world, entity e) {
    return zox_has(e, Frictioned) && zox_has(e, Acceleration3D) && zox_has(e, Gravity3D) && !zox_has(e, DisableGravity);
}

// a body's frame on what it stands on, whoever gathered it: moved, kept on the ground
void physics3_capsule_frame(ecs* world, entity e, const collider_ground3* ground, const physics3_capsule* capsule,
    float dt, float3* position, float3* velocity, byte* grounded) {
    float3 centre = float3_add(float3_sub(*position, ground->origin), capsule->offset);
    const float body_dt = dt > 0 && zox_has(e, ClockDelta) ? zox_getv(e, ClockDelta) : dt;
    byte stood = *grounded;
    const float half_axis = capsule->height * 0.5f - capsule->radius;
    const float3 from = float3_sub(centre, float3_scale(*velocity, body_dt));
    const byte walks = physics3_walks(world, e);
    *grounded = physics3_move_capsule(ground, capsule->radius, half_axis, walks, body_dt, &stood, &centre, velocity);
    if (walks && stood && !*grounded && body_dt > 0) {
        *grounded = physics3_stay_down(ground, capsule->radius, half_axis, body_dt, from, &centre, velocity);
    }
    *position = float3_add(float3_sub(centre, capsule->offset), ground->origin);
}
