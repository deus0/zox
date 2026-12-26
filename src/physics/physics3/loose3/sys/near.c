// Who is near whom: every body's reach laid along the axis they're spread most on and swept, so only those side by side there
//  are looked at. Worked out again each frame, for the frame alone (sys/loose.c)
//  - near: their boxes' spheres would touch this frame as they go, and a little more, for what pushes them in it
#define loose_near_more 0.25f       // metres

typedef struct {
    entity e;
    float3 at;
    float reach;
    int index;          // of its loose_body, once it's wanted
    byte loose;
    byte wanted;        // looked at: loose, by another, holding one, or to be told it's off one
} loose_place;

typedef struct { int a, b; } loose_pair;      // indexes: a before b if they're of a kind, else a stands and b is loose

typedef struct { float low; int place; } loose_edge;    // where a place's reach begins along the axis

static int loose_edge_order(const void* x, const void* y) {
    const loose_edge* p = x;
    const loose_edge* q = y;
    return p->low != q->low ? (p->low > q->low) - (p->low < q->low) : p->place - q->place;
}

static int loose_pair_order(const void* x, const void* y) {
    const loose_pair* p = x;
    const loose_pair* q = y;
    return p->a != q->a ? (p->a > q->a) - (p->a < q->a) : (p->b > q->b) - (p->b < q->b);
}

static byte loose_widest_axis(const loose_place* places, const int count) {
    float3 low = places[0].at, high = low;
    for (int i = 1; i < count; i++) {
        low = float3_min(low, places[i].at);
        high = float3_max(high, places[i].at);
    }
    const float3 wide = float3_sub(high, low);
    return wide.x >= wide.y ? (wide.x >= wide.z ? 0 : 2) : wide.y >= wide.z ? 1 : 2;
}

// pairs of places' indexes: how many there are
static int loose_pairs_find(loose_place* places, const int count, loose_pair** pairs) {
    if (count < 2) {
        return 0;
    }
    const byte axis = loose_widest_axis(places, count);
    int found = 0, held = 0;
    loose_edge* edges = zox_malloc(count * sizeof(loose_edge));
    for (int i = 0; i < count; i++) {
        edges[i] = (loose_edge) { float3_axis_value(places[i].at, axis) - places[i].reach, i };
    }
    qsort(edges, count, sizeof(loose_edge), loose_edge_order);
    for (int i = 0; i < count; i++) {
        loose_place* a = &places[edges[i].place];
        const float high = float3_axis_value(a->at, axis) + a->reach;
        for (int j = i + 1; j < count && edges[j].low <= high; j++) {
            loose_place* b = &places[edges[j].place];
            const float3 apart = float3_sub(a->at, b->at);
            const float reach = a->reach + b->reach;
            if (float3_dot(apart, apart) >= reach * reach) {
                continue;
            }
            if (found == held) {
                held = held ? held * 2 : 32;
                *pairs = zox_realloc(*pairs, held * sizeof(loose_pair));
            }
            (*pairs)[found++] = (loose_pair) { edges[i].place, edges[j].place };
            a->wanted = b->wanted = 1;
        }
    }
    zox_free(edges);
    return found;
}
