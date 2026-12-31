// a way over the ground to somewhere (A*), over the heat's own nodes: level ground is a few big ones
//  - it goes up a block at a time where there's room for its head, down as far as a head's height over it is still its ground's
//    air (2 blocks), and never where nobody can stand or nothing's worked out
//  - hot ground costs its length, colder more, so a way goes along the roads
//  - navi_path_search does a part of a search, all there is of it is in its places: it can go on another frame
#define navi_path_step_cost 1       // blocks of hot ground: a step up costs that much more
#define navi_path_straight 16       // blocks: the longest between two waypoints
#define navi_path_most 4096         // places a search may get to before it's given up

// what's become of a search, or its goal's place (0 or more)
#define navi_path_going -1
#define navi_path_none -2

// the ground beside a block of ground: where one steps to, its heat, none if one can't
static byte navi_path_step(NaviReader* reader, int3 from, int2 way, int3* to) {
    *to = (int3) { from.x + way.x, from.y + 1, from.z + way.y };
    const byte heat = navi_ground(reader, to);
    const byte is_up = to->y > from.y;
    return heat == navi_unknown || (is_up && navi_read(reader, (int3) { from.x, from.y + 2, from.z }) == navi_none) ?
        navi_none : heat;
}

// how wide the node of the heat at a block is
static byte navi_path_node_size(NaviReader* reader, int3 block) {
    const NaviOctree* heat = navi_reader_chunk(reader, block);
    byte size = heat ? octree_size(reader->depth) : 1;
    NaviOctree node = heat ? *heat : octree_leaf(navi_unknown);
    while (size > 1 && octree_is_open(node)) {
        size /= 2;
        node = octree_child(node, byte3_octree_array_index((byte3) { !!(block.x & size), !!(block.y & size), !!(block.z & size) }));
    }
    return size;
}

static byte navi_path_is_level(NaviReader* reader, int3 at, byte size, byte heat) {
    for (byte x = 0; x < size; x++) for (byte z = 0; z < size; z++) {
        const int3 block = { at.x + x, at.y, at.z + z };
        if (navi_read(reader, block) != heat || !navi_is_ground(reader, block)) {
            return 0;
        }
    }
    return 1;
}

static inline int3 navi_path_corner(int3 at, byte size) {
    return (int3) { at.x & ~(size - 1), at.y, at.z & ~(size - 1) };
}

// the place a block of ground is in: the same one from any of its blocks
static PathPlace navi_path_place(NaviReader* reader, int3 at, byte heat) {
    byte size = 1;
    for (byte up = 0; up < navi_drop; up++) {
        const int3 over = { at.x, at.y + up, at.z };
        if (navi_read(reader, over) != heat) {
            break;
        }
        size = byte_max(size, navi_path_node_size(reader, over));
    }
    while (size > 1 && !navi_path_is_level(reader, navi_path_corner(at, size), size, heat)) {
        size /= 2;
    }
    return (PathPlace) { .at = navi_path_corner(at, size), .size = size, .heat = heat };
}

static inline byte navi_path_is_in(const PathPlace* place, int3 at) {
    return at.y == place->at.y && at.x >= place->at.x && at.x < place->at.x + place->size &&
        at.z >= place->at.z && at.z < place->at.z + place->size;
}

static inline float3 navi_path_middle(const PathPlace* place) {
    return (float3) { place->at.x + place->size * 0.5f, place->at.y, place->at.z + place->size * 0.5f };
}

static inline int3 navi_path_centre(const PathPlace* place) {
    return (int3) { place->at.x + place->size / 2, place->at.y, place->at.z + place->size / 2 };
}

// where one leaves a place for the one beside it: by the middle of the smaller one's side
static int3 navi_path_leave(const PathPlace* from, const PathPlace* to) {
    const PathPlace* less = from->size < to->size ? from : to;
    const int x = int_clamp(less->at.x + less->size / 2, to->at.x - 1, to->at.x + to->size);
    const int z = int_clamp(less->at.z + less->size / 2, to->at.z - 1, to->at.z + to->size);
    return (int3) { int_clamp(x, from->at.x, from->at.x + from->size - 1), from->at.y, int_clamp(z, from->at.z, from->at.z + from->size - 1) };
}

static inline float navi_path_heat_cost(byte heat) {
    return sqrtf(navi_hot / (float) heat);
}

static float navi_path_cost(const PathPlace* from, const PathPlace* to) {
    const float each = (navi_path_heat_cost(from->heat) * from->size + navi_path_heat_cost(to->heat) * to->size) / (from->size + to->size);
    return float3_distance(navi_path_middle(from), navi_path_middle(to)) * each + (to->at.y > from->at.y ? navi_path_step_cost : 0);
}

static int navi_path_find(const PathPlaces* places, int3 at) {
    for (int i = 0; i < places->length; i++) {
        if (navi_path_is_in(&places->value[i], at)) {
            return i;
        }
    }
    return -1;
}

// on from a place to all beside it
static void navi_path_spread(NaviReader* reader, int3 goal, int index, PathPlaces* places) {
    const PathPlace from = places->value[index];
    const int2 ways[] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    int last = -1;
    for (byte w = 0; w < 4; w++) for (byte i = 0; i < from.size; i++) {
        const int2 way = ways[w];
        const int3 edge = { from.at.x + (way.x ? (way.x > 0) * (from.size - 1) : i), from.at.y,
            from.at.z + (way.y ? (way.y > 0) * (from.size - 1) : i) };
        if (last >= 0 && navi_path_is_in(&places->value[last], (int3) { edge.x + way.x, places->value[last].at.y, edge.z + way.y })) {
            continue;       // more of the same one
        }
        int3 to;
        const byte heat = navi_path_step(reader, edge, way, &to);
        if (heat == navi_none) {
            last = -1;
            continue;
        }
        last = navi_path_find(places, to);
        if (last < 0) {
            PathPlace place = navi_path_place(reader, to, heat);
            place.cost = FLT_MAX;
            last = places->length;
            add_to_PathPlaces(places, place);
        }
        PathPlace* place = &places->value[last];
        const float cost = from.cost + navi_path_cost(&from, place);
        int3 through;
        if (!place->done && cost < place->cost && navi_path_step(reader, navi_path_leave(&from, place), way, &through) != navi_none) {
            place->cost = cost;
            // what's left as if it were all road: as if open ground it searches half as much but leaves the roads (tst path_search)
            place->whole = cost + float3_distance(navi_path_middle(place), int3_to_float3(goal));
            place->from = index;
        }
    }
}

// a search's start: nothing's got to if one can't stand there
void navi_path_begin(NaviReader* reader, int3 start, PathPlaces* places) {
    const byte heat = navi_ground(reader, &start);
    if (heat != navi_none && heat != navi_unknown) {
        add_to_PathPlaces(places, navi_path_place(reader, start, heat));
    }
}

// a search gone on with by so many places at most: the goal's place once it's got there, navi_path_going, or navi_path_none when
//  there's no way or it has got to more places than it's let
int navi_path_search(NaviReader* reader, int3 goal, int count, int most, PathPlaces* places) {
    const byte heat = navi_ground(reader, &goal);
    if (heat == navi_none || heat == navi_unknown) {
        return navi_path_none;
    }
    for (int i = 0; i < count; i++) {
        int next = -1;
        for (int j = 0; j < places->length; j++) {
            const PathPlace* place = &places->value[j];
            if (!place->done && place->cost < FLT_MAX && (next < 0 || place->whole < places->value[next].whole)) {
                next = j;
            }
        }
        if (next < 0 || places->length > most) {
            return navi_path_none;
        }
        if (navi_path_is_in(&places->value[next], goal)) {
            return next;
        }
        places->value[next].done = 1;
        navi_path_spread(reader, goal, next, places);
    }
    return navi_path_going;
}

// what it costs to go straight from a block of ground to another, FLT_MAX if one can't
//  - width: how far to either side of it the ground's to be there too, blocks
static float navi_path_straight_cost(NaviReader* reader, int3 from, int3 to, float width) {
    const float3 way = { to.x - from.x, 0, to.z - from.z };
    const float length = float3_length(way);
    float most = 0;
    for (int side = -1; side <= 1; side += 2) {
        const float off_x = 0.5f - way.z / length * width * side, off_z = 0.5f + way.x / length * width * side;
        int3 at = from;
        const int samples = (int) ceilf(length * 8);     // the heat's read once a block
        float cost = 0, each = navi_path_heat_cost(navi_read(reader, from));
        for (int i = 1; i <= samples; i++) {
            const int x = (int) floorf(from.x + off_x + way.x * i / samples), z = (int) floorf(from.z + off_z + way.z * i / samples);
            if (x != at.x || z != at.z) {
                int3 next;
                const byte heat = navi_path_step(reader, at, (int2) { x - at.x, z - at.z }, &next);
                if (heat == navi_none) {
                    return FLT_MAX;
                }
                cost += next.y > at.y ? navi_path_step_cost : 0;
                each = navi_path_heat_cost(heat);
                at = next;
            }
            cost += length / samples * each;
        }
        if (at.y != to.y) {
            return FLT_MAX;
        }
        most = float_max(most, cost);
    }
    return most;
}

// from one of a way's points to the next, two a place
static float navi_path_part_cost(const int3* points, const byte* heats, int i) {
    return int3_distance(points[i], points[i + 1]) * (navi_path_heat_cost(heats[i / 2]) + navi_path_heat_cost(heats[(i + 1) / 2])) / 2 +
        (points[i + 1].y > points[i].y ? navi_path_step_cost : 0);
}

// the way a search found to a place, on to its goal: as few points as one can go straight between for no more than the way it found
//  - start: where it is now, it can have moved since the search began. width: how wide it is to either side, blocks
void navi_path_way(NaviReader* reader, int3 start, int3 goal, float width, const PathPlaces* places, int last, PathWaypoints* way) {
    int count = 1;
    for (int i = last; places->value[i].from != i; i = places->value[i].from) {
        count++;
    }
    // each place's blocks one comes in by and leaves by
    int3 points[count * 2];
    byte heats[count];
    int i = last;
    for (int j = count - 1; j >= 0; j--) {
        const PathPlace* place = &places->value[i];
        const PathPlace* before = &places->value[place->from];
        heats[j] = place->heat;
        if (j) {
            points[j * 2] = navi_path_leave(place, before);
            points[j * 2 - 1] = navi_path_leave(before, place);
        }
        i = place->from;
    }
    navi_ground(reader, &start);
    navi_ground(reader, &goal);
    points[0] = navi_path_is_in(&places->value[i], start) ? start : navi_path_centre(&places->value[i]);
    points[count * 2 - 1] = goal;
    for (int at = 0; at < count * 2 - 1;) {
        int next = at + 1;
        float cost = navi_path_part_cost(points, heats, at);
        for (int on = next + 1; on < count * 2 && int3_distance(points[at], points[on]) <= navi_path_straight; on++) {
            cost += navi_path_part_cost(points, heats, on - 1);
            if (navi_path_straight_cost(reader, points[at], points[on], width) > cost + 0.01f) {
                break;
            }
            next = on;
        }
        at = next;
        const float3 point = { points[at].x + 0.5f, points[at].y, points[at].z + 0.5f };
        add_to_PathWaypoints(way, float3_scale(point, reader->scale));
    }
}

// one's to go somewhere: its way there's searched for from its next frame on, and is its PathWaypoints once it's found
void navi_path_to(ecs* world, entity e, float3 goal) {
    zox_setv(e, PathGoal, goal);
    zox_add(e, PathGoalDirty);
}
