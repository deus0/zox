// Where a view's wires go: by the places of what's drawn and not by columns, so a moved node's are right too
//  - straight, else down a gutter, else along a lane over or under the cards between: the cheapest way, by its length, its
//    bends, the cards it goes through and the wires it crosses or lies on
//  - wires from one source, or to one input, can share their way
#define nodegraph_route_points 6
#define nodegraph_route_gap 6           // between two wires side by side
#define nodegraph_route_tries 8         // places side by side tried for each way
#define nodegraph_route_clearance 12    // from a socket to its wire's first bend
#define nodegraph_route_bend 20         // costs, in pixels of wire
#define nodegraph_route_cross 30
#define nodegraph_route_overlap 1000
#define nodegraph_route_blocked 4000

typedef struct {
    int2 low, high;
} NodegraphBlock;

zoxel_dynamic_array(NodegraphBlock)

typedef struct {
    int2 from, to;
    entity source, target;
    color tint;
} NodegraphWire;

zoxel_dynamic_array(NodegraphWire)

static int nodegraph_shared_length(int a, int b, int c, int d) {
    return int_min(int_max(a, b), int_max(c, d)) - int_max(int_min(a, b), int_min(c, d));
}

// a level or upright piece of wire, beside the blocks and the pieces there already
static int nodegraph_segment_cost(const NodegraphBlock_array_d* blocks, const NodegraphWire_array_d* laid, NodegraphWire wire) {
    const int2 a = wire.from, b = wire.to;
    const int length = abs(a.x - b.x) + abs(a.y - b.y);
    if (!length) {
        return 0;
    }
    int cost = 0, shared = 0;
    const byte level = a.y == b.y;
    // along a block's side it keeps off it
    const int2 off = { level ? 0 : nodegraph_route_gap, level ? nodegraph_route_gap : 0 };
    for (size_t i = 0; i < blocks->size; i++) {
        const NodegraphBlock block = blocks->data[i];
        if (int_min(a.x, b.x) < block.high.x + off.x && int_max(a.x, b.x) > block.low.x - off.x &&
            int_min(a.y, b.y) < block.high.y + off.y && int_max(a.y, b.y) > block.low.y - off.y) {
            cost += nodegraph_route_blocked;
        }
    }
    for (size_t i = 0; i < laid->size; i++) {
        const NodegraphWire other = laid->data[i];
        const byte joined = other.source == wire.source || other.target == wire.target;
        const int across = nodegraph_shared_length(a.x, b.x, other.from.x, other.to.x);
        const int upright = nodegraph_shared_length(a.y, b.y, other.from.y, other.to.y);
        if (level == (other.from.y == other.to.y)) {
            const int along = level ? across : upright, apart = -(level ? upright : across);
            if (along > 0 && apart < nodegraph_route_gap) {
                if (!joined) {
                    cost += nodegraph_route_overlap;
                } else if (!apart) {
                    shared = int_max(shared, along);
                }
            }
        } else if (!joined && across >= 0 && upright >= 0) {
            cost += nodegraph_route_cross;
        }
    }
    return cost + length - shared;
}

// points if they cost less than best, which is then theirs
static void nodegraph_route_try(const NodegraphBlock_array_d* blocks, const NodegraphWire_array_d* laid, NodegraphWire wire,
    const int2* points, int cost, int* best, int2* route)
{
    for (int i = 1; i < nodegraph_route_points && cost < *best; i++) {
        wire.from = points[i - 1];
        wire.to = points[i];
        cost += nodegraph_segment_cost(blocks, laid, wire);
    }
    if (cost < *best) {
        *best = cost;
        memcpy(route, points, nodegraph_route_points * sizeof(int2));
    }
}

// a wire's points from its socket to the other, the last ones the same if it needs fewer
static void nodegraph_route(const NodegraphBlock_array_d* blocks, const NodegraphWire_array_d* laid, NodegraphWire wire, int2* route) {
    const int2 a = wire.from, b = wire.to;
    int best = INT_MAX;
    if (a.y == b.y && a.x < b.x) {
        nodegraph_route_try(blocks, laid, wire, (int2[]) { a, b, b, b, b, b }, 0, &best, route);
    }
    for (int i = 0; i < nodegraph_route_tries * 2; i++) {
        const int offset = nodegraph_route_clearance + i / 2 * nodegraph_route_gap;
        const int x = i % 2 ? a.x + offset : b.x - offset;
        if (x > a.x && x < b.x) {
            nodegraph_route_try(blocks, laid, wire, (int2[]) { a, { x, a.y }, { x, b.y }, b, b, b },
                2 * nodegraph_route_bend, &best, route);
        }
    }
    // nothing in its way: a lane is only longer
    if (best <= abs(a.x - b.x) + abs(a.y - b.y) + 2 * nodegraph_route_bend) {
        return;
    }
    for (size_t i = 0; i < blocks->size * 2; i++) {
        const NodegraphBlock block = blocks->data[i / 2];
        for (int j = 0; j < nodegraph_route_tries; j++) {
            const int offset = nodegraph_route_clearance + j * nodegraph_route_gap;
            const int lane = i % 2 ? block.high.y + offset : block.low.y - offset;
            const int2 points[] = { a, { a.x + offset, a.y }, { a.x + offset, lane }, { b.x - offset, lane }, { b.x - offset, b.y }, b };
            // of lanes as long, the closer to where it goes
            nodegraph_route_try(blocks, laid, wire, points, 4 * nodegraph_route_bend + abs(lane - b.y) / 16, &best, route);
        }
    }
}

static int nodegraph_wire_compare(const void* a, const void* b) {
    const NodegraphWire* c = a;
    const NodegraphWire* d = b;
    return abs(c->from.x - c->to.x) + abs(c->from.y - c->to.y) - abs(d->from.x - d->to.x) - abs(d->from.y - d->to.y);
}

// every wire drawn, the short ones first: a long one has more ways round
// kept if it goes the same way: each of its lines by its key and which it is
static void nodegraph_spawn_wire(ecs* world, entity list, byte layer, const int2* points, color tint) {
    lint key = nodegraph_key(nodegraph_kind_wire, 0, 0, (tint.r << 16) + (tint.g << 8) + tint.b);
    for (int i = 0; i < nodegraph_route_points; i++) {
        key = nodegraph_key_add(nodegraph_key_add(key, (ulong) points[i].x), (ulong) points[i].y);
    }
    int kept = 0;
    while (nodegraph_keep(world, nodegraph_key_add(key, (ulong) kept))) {
        kept++;
    }
    if (kept) {
        return;
    }
    entity lines[nodegraph_route_points * panel_wire_lines];
    const int count = spawn_panel_wire(world, list, points, nodegraph_route_points, tint, panel_wire_thickness, layer, lines);
    for (int i = 0; i < count; i++) {
        nodegraph_keyed(world, lines[i], nodegraph_key_add(key, (ulong) i));
    }
}

static void nodegraph_route_all(ecs* world, entity list, byte layer, const NodegraphBlock_array_d* blocks, NodegraphWire_array_d* wires) {
    NodegraphWire_array_d* laid = create_NodegraphWire_array_d(initial_dynamic_array_size);
    qsort(wires->data, wires->size, sizeof(NodegraphWire), nodegraph_wire_compare);
    for (size_t i = 0; i < wires->size; i++) {
        NodegraphWire wire = wires->data[i];
        int2 points[nodegraph_route_points];
        nodegraph_route(blocks, laid, wire, points);
        nodegraph_spawn_wire(world, list, layer, points, wire.tint);
        for (int j = 1; j < nodegraph_route_points; j++) {
            if (!int2_equals(points[j - 1], points[j])) {
                wire.from = points[j - 1];
                wire.to = points[j];
                NodegraphWire_array_d_add(laid, wire);
            }
        }
    }
    dispose_NodegraphWire_array_d(laid);
}
