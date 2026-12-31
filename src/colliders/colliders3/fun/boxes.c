// solid boxes as a shape: the world's (SolidBox: a door, a wall, a fixed crate), each turned as it is,
//  gathered once a run of a system for the capsules it moves, nothing kept. And a capsule's push out of them
typedef struct {
    obb* boxes;
    entity* entities;   // whose each is
    int count;
} collider_boxes3;

static inline void collider_boxes3_dispose(collider_boxes3* boxes) {
    zox_free(boxes->boxes);
    zox_free(boxes->entities);
    *boxes = (collider_boxes3) { 0 };
}

static inline collider_boxes3 collider_boxes3_gather(ecs* world) {
    collider_boxes3 found = { 0 };
    int held = 0;
    iter it = zox_each_id(world, zox_id(SolidBox));
    while (zox_each_next(it)) {
        if (found.count + it.count > held) {
            held = int_max(found.count + it.count, held * 2);
            found.boxes = zox_realloc(found.boxes, held * sizeof(obb));
            found.entities = zox_realloc(found.entities, held * sizeof(entity));
        }
        for (int i = 0; i < it.count; i++) {
            found.entities[found.count] = it.entities[i];
            found.count += collider_moving_box(world, it.entities[i], &found.boxes[found.count]);
        }
    }
    return found;
}

// the same with a way through them (a body's ColliderHole): each it goes in cut round it. The caller disposes both
static inline collider_boxes3 collider_boxes3_open(const collider_boxes3* boxes, const obb* hole) {
    collider_boxes3 open = { 0 };
    if (!boxes->count) {
        return open;
    }
    int held = boxes->count + 12;
    open.boxes = zox_realloc(NULL, held * sizeof(obb));
    open.entities = zox_realloc(NULL, held * sizeof(entity));
    for (int i = 0; i < boxes->count; i++) {
        obb left[6];
        const int count = obb_cut(&boxes->boxes[i], hole, left);
        if (open.count + count > held) {
            held = held * 2 + 6;
            open.boxes = zox_realloc(open.boxes, held * sizeof(obb));
            open.entities = zox_realloc(open.entities, held * sizeof(entity));
        }
        for (int j = 0; j < count; j++) {
            open.entities[open.count] = boxes->entities[i];
            open.boxes[open.count++] = left[j];
        }
    }
    return open;
}

// the first of them a way from one point to another goes in: its place in them, -1 for none, how far along (0 to 1) and the way out there
static inline int collider_boxes3_ray(const collider_boxes3* boxes, float3 from, float3 to, float* along, float3* normal) {
    int first = -1;
    *along = 1;
    for (int i = 0; i < boxes->count; i++) {
        float at;
        float3 out;
        if (obb_ray(&boxes->boxes[i], from, to, &at, &out) && (first < 0 || at < *along)) {
            first = i;
            *along = at;
            *normal = out;
        }
    }
    return first;
}

// how far a line's point is past a box's half sizes, 0 on the axes it's inside on
static inline float3 collider_past_box(const float3 from, const float3 way, const float t, const float3 half) {
    const float3 at = float3_add(from, float3_scale(way, t));
    return float3_sub(at, (float3) { clampf(at.x, -half.x, half.x), clampf(at.y, -half.y, half.y), clampf(at.z, -half.z, half.z) });
}

// a capsule, its two ends and its radius, against a turned box: how deep, and its way out
//  - its line outside: away from the box's closest point, so it goes round an edge; its line in the box: the nearest face
static inline byte collider_capsule_box(float3 bottom, float3 top, float radius, const obb* box, float* depth, float3* normal) {
    const float3 half = box->half, a = float3_sub(bottom, box->centre), b = float3_sub(top, box->centre);
    const float3 from = { float3_dot(a, box->axes[0]), float3_dot(a, box->axes[1]), float3_dot(a, box->axes[2]) };
    const float3 to = { float3_dot(b, box->axes[0]), float3_dot(b, box->axes[1]), float3_dot(b, box->axes[2]) };
    const float3 low = float3_min(from, to), high = float3_max(from, to), way = float3_sub(to, from);
    if (low.x > half.x + radius || low.y > half.y + radius || low.z > half.z + radius ||
        high.x < -half.x - radius || high.y < -half.y - radius || high.z < -half.z - radius) {
        return 0;
    }
    // the closest point along it: the distance squared's slope only grows, halved to where it's 0
    float begin = 0, end = 1;
    for (int i = 0; i < 16; i++) {
        const float t = (begin + end) * 0.5f;
        if (float3_dot(collider_past_box(from, way, t, half), way) > 0) {
            end = t;
        } else {
            begin = t;
        }
    }
    float3 out = collider_past_box(from, way, (begin + end) * 0.5f, half);
    const float distance = float3_length(out);
    if (distance >= radius) {
        return 0;
    }
    if (distance > 1e-5f) {
        *depth = radius - distance;
        out = float3_scale(out, 1 / distance);
    } else {
        *depth = 1e9f;
        for (int axis = 0; axis < 3; axis++) {
            const float side = float3_axis_value(half, axis) + radius;
            const float up = side - float3_axis_value(low, axis), down = side + float3_axis_value(high, axis);
            if (fminf(up, down) < *depth) {
                *depth = fminf(up, down);
                out = float3_zero;
                *float3_axis(&out, axis) = up < down ? 1 : -1;
            }
        }
    }
    *normal = float3_add(float3_add(float3_scale(box->axes[0], out.x), float3_scale(box->axes[1], out.y)), float3_scale(box->axes[2], out.z));
    return 1;
}

// what a capsule stands on and bumps into: a grid of heights, solid boxes, or both (none: its heights NULL, 0 boxes)
typedef struct {
    collider_heights3 heights;
    collider_boxes3 boxes;
    float3 origin;      // of the heights and of the capsule's place, the world's: boxes are where they are in it
} collider_ground3;

// its push out of them by the deepest
static inline byte collider_ground3_push(const collider_ground3* ground, float3 bottom, float3 top, float radius, float3* push, float3* normal) {
    const collider_heights3* heights = &ground->heights;
    byte found = collider_capsule_push(heights->heights, heights->cells, heights->size, bottom, top, radius, push, normal);
    if (!ground->boxes.count) {
        return found;
    }
    float deepest = found ? float3_length(*push) : 0;
    bottom = float3_add(bottom, ground->origin);
    top = float3_add(top, ground->origin);
    for (int i = 0; i < ground->boxes.count; i++) {
        float3 out;
        float depth;
        if (collider_capsule_box(bottom, top, radius, &ground->boxes.boxes[i], &depth, &out) && depth > deepest) {
            deepest = depth;
            *normal = out;
            *push = float3_scale(out, depth);
            found = 1;
        }
    }
    return found;
}
