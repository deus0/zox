// A way on foot through a level: straight from one LevelWay to another one can walk to, and through open portals
//  - looked for as it's asked: doors, lifts and portals are where they are now
#define level_path_stride 0.35f     // metres between the places its ground's felt for
#define level_path_step 0.35f       // up in a stride, or down
#define level_path_drop 3.0f        // off an edge, down to the ground it goes on along
#define level_path_far 14.0f        // metres walked straight at most
#define level_path_side 0.28f       // either side of it that's clear
#define level_portal_lip 0.1f       // metres a portal's off the ground that one still walks in at
#define level_portal_drop 4.0f      // and out of, down to it
#define level_portal_front 0.6f     // metres out of a portal it's walked to first

typedef struct {
    float3 next;            // the first place to walk to, on the ground
    float3 into;            // where it's a portal: past it, to walk on in
    float length;           // metres, all of it
    byte found, portal;
} level_path;

typedef struct {
    float3 at, into;
    float cost;
    int from, pair;         // pair: the portal it leads to
    byte high;              // a portal too high to walk in at, only out of
    byte done, through;     // it's got to by the portal it's from
} level_path_place;

// has a door or a lift power, by its switches, this one being so
static byte level_switches_on(ecs* world, entity mover, entity sw, byte pressed) {
    byte all = 1, any = 0;
    zox_each_linked(world, SwitchLinks, mover, e) {
        const byte on = e == sw ? pressed : zox_has(e, SwitchOn);
        all &= on;
        any |= on;
    }
    return (zox_has(mover, PowerStays) && zox_has(mover, LevelPowered)) || (zox_has(mover, PowerAny) ? any : all);
}

// where e is among some, -1 if it isn't
static int entity_index_of(const entity* some, int count, entity e) {
    for (int i = 0; i < count; i++) {
        if (some[i] == e) {
            return i;
        }
    }
    return -1;
}

// the level's solid boxes and how far each reaches, lows then highs: a walk asks only those along it, of hundreds
typedef struct {
    collider_boxes3 all, along;
    float3* lows;
    float3* highs;
} level_path_boxes;

static level_path_boxes level_path_gather(ecs* world, entity sw, byte on) {
    level_path_boxes b = { .all = collider_boxes3_gather(world) };
    if (sw) {
        // what it powers, where that would be with it so
        zox_each_link(world, sw, SwitchLinks, mover) {
            const int at = entity_index_of(b.all.entities, b.all.count, mover);
            if (at >= 0) {
                const float3 rest = zox_getv(mover, LevelRest);
                b.all.boxes[at].centre = level_switches_on(world, mover, sw, on) ? float3_add(rest, zox_getv(mover, LevelRise)) : rest;
            }
        }
    }
    const int count = b.all.count + 1;
    b.along.boxes = zox_realloc(NULL, count * sizeof(obb));
    b.along.entities = zox_realloc(NULL, count * sizeof(entity));
    b.lows = zox_realloc(NULL, count * sizeof(float3));
    b.highs = zox_realloc(NULL, count * sizeof(float3));
    for (int i = 0; i < b.all.count; i++) {
        const obb* box = &b.all.boxes[i];
        const float3 reach = { obb_reach(box, float3_right), obb_reach(box, float3_up), obb_reach(box, float3_forward) };
        b.lows[i] = float3_sub(box->centre, reach);
        b.highs[i] = float3_add(box->centre, reach);
    }
    return b;
}

static void level_path_dispose(level_path_boxes* b) {
    collider_boxes3_dispose(&b->all);
    collider_boxes3_dispose(&b->along);
    zox_free(b->lows);
    zox_free(b->highs);
}

// those a walk from one place to another could meet, however low it gets
static void level_path_along(level_path_boxes* b, float3 from, float3 to) {
    b->along.count = 0;
    for (int i = 0; i < b->all.count; i++) {
        const float3 low = b->lows[i], high = b->highs[i];
        if (low.x < fmaxf(from.x, to.x) + 1 && high.x > fminf(from.x, to.x) - 1 && low.z < fmaxf(from.z, to.z) + 1 && high.z > fminf(from.z, to.z) - 1) {
            b->along.boxes[b->along.count++] = b->all.boxes[i];
        }
    }
}

// the ground under a point, no further up or down than these
static byte level_path_ground(const collider_boxes3* boxes, float3 at, float up, float down, float* y) {
    float along;
    float3 normal;
    const float3 from = { at.x, at.y + up, at.z }, to = { at.x, at.y - down, at.z };
    if (collider_boxes3_ray(boxes, from, to, &along, &normal) < 0 || normal.y < 0.7f) {
        return 0;
    }
    *y = from.y + (to.y - from.y) * along;
    return 1;
}

// can one walk straight from a place on the ground to another
static byte level_path_walks(level_path_boxes* all, float3 from, float3 to) {
    const float3 flat = { to.x - from.x, 0, to.z - from.z };
    const float length = float3_length(flat);
    if (length > level_path_far) {
        return 0;
    }
    level_path_along(all, from, to);
    const collider_boxes3* boxes = &all->along;
    const float3 way = length > 0.01f ? float3_scale(flat, 1 / length) : float3_right;
    const float3 side = float3_scale((float3) { way.z, 0, -way.x }, level_path_side);
    const int strides = ceilf(length / level_path_stride);
    float3 at = from;
    for (int i = 1; i <= strides; i++) {
        float3 next = float3_add(from, float3_scale(flat, (float) i / strides));
        next.y = at.y;
        float ground;
        if (!level_path_ground(boxes, next, level_path_step, level_path_drop, &ground)) {
            return 0;
        }
        next.y = fmaxf(ground, at.y - level_path_step);     // over an edge first, then down
        for (int k = -1; k <= 1; k++) {
            for (byte high = 0; high < 2; high++) {
                const float3 off = float3_add(float3_scale(side, k), (float3) { 0, high ? 1.2f : 0.45f, 0 });
                float along;
                float3 normal;
                if (collider_boxes3_ray(boxes, float3_add(at, off), float3_add(next, off), &along, &normal) >= 0) {
                    return 0;
                }
            }
        }
        at = (float3) { next.x, ground, next.z };
    }
    return fabsf(at.y - to.y) < 0.6f;
}

static int level_path_places(ecs* world, const collider_boxes3* boxes, level_path_place* places, int most) {
    int count = 0;
    zox_each_begin(LevelWay);
        if (count < most) {
            places[count++] = (level_path_place) { .at = zox_getv(e, Position3D), .pair = -1 };
        }
    zox_each_end();
    entity portals[most + 1];
    const int first = count;
    zox_each_begin(Portal);
        const entity other = zox_get_link(world, e, PortalLink);
        if (count >= most || !zox_valid(other)) {
            continue;
        }
        const quad3 q = portal_quad(world, e);
        const float3 normal = quad3_normal(&q);
        float3 at = float3_add(q.position, float3_scale(normal, level_portal_front));
        // one on a wall, ground under it
        if (fabsf(normal.y) > 0.3f || !level_path_ground(boxes, at, 0, q.half.y + level_portal_drop, &at.y)) {
            continue;
        }
        portals[count] = e;
        float3 into = float3_add(q.position, float3_scale(normal, -level_portal_front));
        into.y = at.y;
        places[count++] = (level_path_place) { .at = at, .into = into, .pair = -1, .high = q.position.y - q.half.y - at.y > level_portal_lip };
    zox_each_end();
    for (int i = first; i < count; i++) {
        for (int j = first; j < count; j++) {
            if (zox_get_link(world, portals[i], PortalLink) == portals[j]) {
                places[i].pair = j;
            }
        }
    }
    return count;
}

// the way from a place on the ground to another, as it would be with a switch on or off (0: with all as they are)
level_path level_path_find_with(ecs* world, float3 from, float3 to, entity sw, byte on) {
    level_path_boxes boxes = level_path_gather(world, sw, on);
    int most = 2;
    zox_each_begin(LevelWay);
        most += zox_valid(e);
    zox_each_end();
    zox_each_begin(Portal);
        most += zox_valid(e);
    zox_each_end();
    level_path_place places[most];
    const int count = level_path_places(world, &boxes.all, places, most - 2) + 2;
    const int start = count - 2, end = count - 1;
    level_path path = { 0 };
    level_path_ground(&boxes.all, from, 0.5f, 1.5f, &from.y);
    level_path_ground(&boxes.all, to, 0.5f, 1.5f, &to.y);
    places[start] = (level_path_place) { .at = from, .pair = -1 };
    places[end] = (level_path_place) { .at = to, .pair = -1 };
    for (int i = 0; i < count; i++) {
        places[i].cost = i == start ? 0 : FLT_MAX;
        places[i].from = -1;
    }
    while (1) {
        int at = -1;
        for (int i = 0; i < count; i++) {
            if (!places[i].done && places[i].cost < FLT_MAX && (at < 0 || places[i].cost < places[at].cost)) {
                at = i;
            }
        }
        if (at < 0 || at == end) {
            break;
        }
        places[at].done = 1;
        for (int i = 0; i < count; i++) {
            const byte through = places[at].pair == i && !places[at].high;
            const float cost = places[at].cost + (through ? 1 : float3_distance(places[at].at, places[i].at));
            if (!places[i].done && cost < places[i].cost && (through || level_path_walks(&boxes, places[at].at, places[i].at))) {
                places[i].cost = cost;
                places[i].from = at;
                places[i].through = through;
            }
        }
    }
    level_path_dispose(&boxes);
    if (places[end].from < 0) {
        return path;
    }
    path.found = 1;
    path.length = places[end].cost;
    int step = end;
    while (places[step].from != start) {
        step = places[step].from;
    }
    // there already: on to the next, in at a portal's front
    path.next = places[step].at;
    if (places[step].pair >= 0 && !places[step].high) {
        for (int i = end; i != start; i = places[i].from) {
            path.portal |= places[i].through && places[i].from == step;
        }
        path.into = places[step].into;
    }
    return path;
}

// the way from a place on the ground to another
level_path level_path_find(ecs* world, float3 from, float3 to) {
    return level_path_find_with(world, from, to, 0, 0);
}
