#define wear_dye 2      // how deep its colour is in the skin: a part hanging by takes the first layer off (combine_parts_between)

// a wear node's cloth, grown on a flat grid of its body's flesh (chunks3's combine_flesh: each cell's part, an entry + 1)
//  - out from the skin it covers, each cell its nearest part's; then down from what sticks out; what's in it is filled, so the
//    cloth and the body in it are one solid shape
//  - none by a part its own isn't joined to (an arm by the ribs, two legs): a voxel between them, as bodies' parts have
//  - the skin under it takes its colour, so where it had no room there's cloth to see all the same
typedef struct {
    const wear_body* body;
    const byte* flesh;
    byte* cloth;            // each cell's part, 0 none
    byte* before;           // the graph's earlier wear nodes', the same
    int3 size;
    int low[wear_entries_max], high[wear_entries_max];
    byte levels[wear_entries_max];      // how many parts each hangs from
} wear_grid;

static inline int wear_at(const wear_grid* g, int3 p) {
    return (p.x * g->size.y + p.y) * g->size.z + p.z;
}

static inline byte wear_inside(const wear_grid* g, int3 p) {
    return p.x >= 0 && p.y >= 0 && p.z >= 0 && p.x < g->size.x && p.y < g->size.y && p.z < g->size.z;
}

static inline byte wear_covers(const wear_grid* g, byte entry, int y) {
    return y >= g->low[entry - 1] && y <= g->high[entry - 1];
}

static inline byte wear_joined(const wear_body* body, byte a, byte b) {
    return a == b || body->parents[a - 1] == b || body->parents[b - 1] == a;
}

// the skin under it, a cell of flesh with air by it, or that far in (deep)
static byte wear_skin(const wear_grid* g, int3 p, byte deep) {
    const byte part = g->flesh[wear_at(g, p)];
    if (!part || !wear_covers(g, part, p.y)) {
        return 0;
    }
    for (byte d = 0; d < 6; d++) {
        int3 q = p;
        for (byte i = 0; i < deep; i++) {
            q = int3_add(q, get_direction_int3(d));
            if (!wear_inside(g, q) || !g->flesh[wear_at(g, q)]) {
                return part;
            }
        }
    }
    return 0;
}

// out from the skin, reach cells across and one up and down
static void wear_grow(wear_grid* g, int reach) {
    const int cells = g->size.x * g->size.y * g->size.z;
    int* nearest = malloc((cells + 1) * sizeof(int));
    for (int i = 0; i < cells; i++) {
        nearest[i] = INT_MAX;
    }
    int3 p;
    for (p.x = 0; p.x < g->size.x; p.x++)
    for (p.y = 0; p.y < g->size.y; p.y++)
    for (p.z = 0; p.z < g->size.z; p.z++) {
        const byte part = wear_skin(g, p, 1);
        if (!part) {
            continue;
        }
        for (int x = -reach; x <= reach; x++)
        for (int y = -1; y <= 1; y++)
        for (int z = -reach; z <= reach; z++) {
            const int3 q = { p.x + x, p.y + y, p.z + z };
            const int away = x * x + z * z + 2 * y * y;
            if (away > reach * reach + 1 || !wear_inside(g, q) || !wear_covers(g, part, q.y)) {
                continue;
            }
            const int i = wear_at(g, q);
            // (as near to two: the one that hangs from fewer, then the first, so both sides come out alike)
            const byte other = g->cloth[i];
            if (!g->flesh[i] && (away < nearest[i] || (away == nearest[i] && (g->levels[part - 1] < g->levels[other - 1] ||
                (g->levels[part - 1] == g->levels[other - 1] && part < other))))) {
                nearest[i] = away;
                g->cloth[i] = part;
            }
        }
    }
    free(nearest);
}

// the part cloth goes on with at a row under its own: the next one down that it covers, none past the last
static byte wear_below(const wear_grid* g, byte part, int y) {
    while (part && !wear_covers(g, part, y)) {
        const byte kind = wear_part(g->body->slots[part - 1]);
        byte next = 0;
        for (int i = 0; i < g->body->count && !next; i++) {
            const byte its = wear_part(g->body->slots[i]);
            next = g->body->parents[i] == part && (its == kind || (kind == wear_chest && its == wear_hips)) && g->low[i] < g->low[part - 1] ? i + 1 : 0;
        }
        part = next;
    }
    return part;
}

// at the edge of its row's cloth, x and z only
static byte wear_row_edge(const wear_grid* g, const byte* cells, int3 p) {
    static const byte ways[4] = { 0, 1, 4, 5 };     // (get_direction_int3's across)
    for (byte w = 0; w < 4; w++) {
        const int3 q = int3_add(p, get_direction_int3(ways[w]));
        if (!wear_inside(g, q) || (!cells[wear_at(g, q)] && !g->flesh[wear_at(g, q)])) {
            return 1;
        }
    }
    return 0;
}

// a row in so many: straight down is never, 45 degrees every one
static inline byte wear_row_in(float fall, float* in) {
    *in += 1 - fall;
    if (*in < 1) {
        return 0;
    }
    *in -= 1;
    return 1;
}

// down from what sticks out: a row is at least the one over it, drawn in by a cell now and then, to row last
static void wear_fall(wear_grid* g, float fall, int last) {
    float in = 0;
    int3 p;
    for (p.y = g->size.y - 2; p.y >= last && fall > 0; p.y--) {
        const byte drawn = wear_row_in(fall, &in);
        for (p.x = 0; p.x < g->size.x; p.x++)
        for (p.z = 0; p.z < g->size.z; p.z++) {
            const int i = wear_at(g, p);
            const int3 up = { p.x, p.y + 1, p.z };
            const byte over = g->cloth[wear_at(g, up)];
            if (g->cloth[i] || g->flesh[i] || !over || (drawn && wear_row_edge(g, g->cloth, up))) {
                continue;
            }
            g->cloth[i] = wear_below(g, over, p.y);
        }
    }
}

// the hips' entry + 1, 0 none
static byte wear_hips_entry(const wear_body* body) {
    byte hips = 0;
    for (int i = 0; i < body->count && !hips; i++) {
        hips = wear_part(body->slots[i]) == wear_hips ? i + 1 : 0;
    }
    return hips;
}

// round both legs at once, from the hips' outline down: one voxel thick, the hips'
static void wear_join_legs(wear_grid* g, byte hips, float fall) {
    const int bottom = g->body->at[hips - 1].y;
    byte* filled = calloc(g->size.x * g->size.y * g->size.z + 1, 1);
    float in = 0;
    int3 p;
    for (p.y = g->size.y - 1; p.y >= 0; p.y--) {
        const byte drawn = p.y < bottom && wear_row_in(fall, &in);
        for (p.x = 0; p.x < g->size.x; p.x++)
        for (p.z = 0; p.z < g->size.z; p.z++) {
            const int i = wear_at(g, p);
            const byte part = g->cloth[i] ? g->cloth[i] : g->flesh[i];
            const byte leg = part && wear_part(g->body->slots[part - 1]) == wear_leg;
            if (p.y < bottom + 3) {
                filled[i] = part && (leg ? wear_covers(g, part, p.y) : part == hips);
            }
            const int3 up = { p.x, p.y + 1, p.z };
            if (p.y < bottom && !filled[i] && filled[wear_at(g, up)] && !(drawn && wear_row_edge(g, filled, up))) {
                filled[i] = 1;
            }
            // (legs of their own no more: what was theirs beside the hips is the hips')
            g->cloth[i] = !leg || !g->cloth[i] ? g->cloth[i] : p.y >= bottom ? hips : 0;
        }
    }
    // down to where the legs are covered
    int end = wear_no_end;
    for (int i = 0; i < g->body->count; i++) {
        end = wear_part(g->body->slots[i]) == wear_leg && g->low[i] <= g->high[i] ? int_min(end, g->low[i]) : end;
    }
    for (p.y = int_max(0, end); p.y < bottom && p.y < g->size.y; p.y++)
    for (p.x = 0; p.x < g->size.x; p.x++)
    for (p.z = 0; p.z < g->size.z; p.z++) {
        const int i = wear_at(g, p);
        if (!filled[i] || g->flesh[i]) {
            continue;
        }
        static const byte ways[4] = { 0, 1, 4, 5 };
        for (byte w = 0; w < 4; w++) {
            const int3 q = int3_add(p, get_direction_int3(ways[w]));
            if (!wear_inside(g, q) || !filled[wear_at(g, q)]) {
                g->cloth[i] = hips;
                break;
            }
        }
    }
    free(filled);
}

// cloth by a part its own isn't joined to gives way: to flesh, to an earlier node's, to cloth of one that hangs from fewer parts, both of as many. Its colour
//  is kept for clothes under it (chunks3's combine_fit_place)
static void wear_part_ways(wear_grid* g) {
    const int cells = g->size.x * g->size.y * g->size.z;
    byte* gives = calloc(cells + 1, 1);
    int3 p;
    for (p.x = 0; p.x < g->size.x; p.x++)
    for (p.y = 0; p.y < g->size.y; p.y++)
    for (p.z = 0; p.z < g->size.z; p.z++) {
        const int i = wear_at(g, p);
        const byte part = g->cloth[i];
        gives[i] = part && g->before[i] && !wear_joined(g->body, part, g->before[i]);
        for (byte d = 0; d < 6 && part; d++) {
            const int3 q = int3_add(p, get_direction_int3(d));
            if (!wear_inside(g, q)) {
                continue;
            }
            const int j = wear_at(g, q);
            const byte other = g->flesh[j] ? g->flesh[j] : g->before[j] ? g->before[j] : g->cloth[j];
            gives[i] |= other && !wear_joined(g->body, part, other) && (g->flesh[j] || g->before[j] || g->levels[part - 1] >= g->levels[other - 1]);
        }
    }
    for (int i = 0; i < cells; i++) {
        g->cloth[i] = gives[i] ? (g->before[i] ? 0 : wear_given) : g->cloth[i];
    }
    free(gives);
}

static void wear_write(ecs* world, const wear_grid* g, entity model, byte voxel, byte first) {
    const byte depth = zox_getv(model, NodeDepth);
    const int length = octree_size(depth);
    const size_t volume = (size_t) length * length * length;
    byte* voxels = calloc(volume, 1);
    byte* parts = calloc(volume, 1);
    spinlock* lock = zox_octree_lock(world, model);
    zox_octree_lock_begin(lock);
    VoxelNode* tree = zox_getm(model, VoxelNode);
    BoneNode* bones = zox_getm(model, BoneNode);
    octree_fill_grid(tree, sizeof(VoxelNode), octree_type_offset_VoxelNode, 0, depth, int3_zero, int3_zero, voxels, sizeof(byte), length, 0);
    if (!first) {       // (a run again starts with none)
        octree_fill_grid(bones, sizeof(BoneNode), octree_type_offset_BoneNode, 0, depth, int3_zero, int3_zero, parts, sizeof(byte), length, 0);
    }
    int3 p;
    for (p.x = 0; p.x < g->size.x && p.x < length; p.x++)
    for (p.y = 0; p.y < g->size.y && p.y < length; p.y++)
    for (p.z = 0; p.z < g->size.z && p.z < length; p.z++) {
        const int i = wear_at(g, p);
        const byte part = g->cloth[i] ? g->cloth[i] : wear_skin(g, p, wear_dye);
        if (part) {
            const size_t at = ((size_t) p.x * length + p.y) * length + p.z;
            voxels[at] = voxel;
            parts[at] = part == wear_given ? 0 : part;
        }
    }
    collapse_VoxelNode(tree);
    collapse_BoneNode(bones);
    octree_from_grid(tree, sizeof(VoxelNode), octree_type_offset_VoxelNode, 0, depth, int3_zero, voxels, length, int3_single(length));
    octree_from_grid(bones, sizeof(BoneNode), octree_type_offset_BoneNode, 0, depth, int3_zero, parts, length, int3_single(length));
    zox_octree_lock_end(lock);
    free(voxels);
    free(parts);
}

// the cloth a model has from the graph's earlier wear nodes
static void wear_before(ecs* world, wear_grid* g, entity model) {
    const byte depth = zox_getv(model, NodeDepth);
    int3 p;
    for (p.x = 0; p.x < g->size.x; p.x++)
    for (p.y = 0; p.y < g->size.y; p.y++)
    for (p.z = 0; p.z < g->size.z; p.z++) {
        const int i = wear_at(g, p);
        g->before[i] = g->flesh[i] ? 0 : getv_BoneNode(zox_get(model, BoneNode), depth, int3_to_byte3(p));
    }
}

static void wear_make(ecs* world, entity model, const wear_body* body, const wear_look* look, byte first) {
    const int reach = wear_reach(look->loose);
    wear_grid g = { .body = body };
    byte* flesh = combine_flesh(world, model, (int3) { reach, 1, reach }, &g.size);
    g.flesh = flesh;
    g.cloth = calloc((size_t) g.size.x * g.size.y * g.size.z + 1, 1);
    g.before = calloc((size_t) g.size.x * g.size.y * g.size.z + 1, 1);
    if (!first) {
        wear_before(world, &g, model);
    }
    for (int i = 0; i < body->count; i++) {
        for (byte part = body->parents[i]; part && g.levels[i] < body->count; part = body->parents[part - 1]) {
            g.levels[i]++;
        }
    }
    wear_rows(body, look, g.low, g.high);
    if (reach > 0) {
        wear_grow(&g, reach);
        const byte hips = look->joined ? wear_hips_entry(body) : 0;
        wear_fall(&g, look->fall, hips ? body->at[hips - 1].y : 0);
        if (hips) {
            wear_join_legs(&g, hips, look->fall);
        }
        wear_part_ways(&g);
    }
    for (int i = 0; i < body->count && look->joined; i++) {
        if (wear_part(body->slots[i]) == wear_leg) {
            g.high[i] = g.low[i] - 1;       // (nor their skin)
        }
    }
    wear_write(world, &g, model, look->voxel, first);
    free(g.cloth);
    free(g.before);
    free(flesh);
}

// waits for the parts it's made round (a finer Block Res makes them again)
void model_wear_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ModelRun);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ModelRun, run);
        const GraphStack* stack = zox_valid(run->graph) ? zox_get(run->graph, GraphStack) : NULL;
        wear_body body;
        if (!stack || !run->step || run->step > stack->count || !wear_body_read(world, e, &body)) {
            zox_remove(e, GenerateWear);
            continue;
        }
        byte made = 1;
        for (int j = 0; j < body.count && made; j++) {
            made = !zox_valid(body.voxes[j]) || !zox_has(body.voxes[j], Generating);
        }
        if (!made) {
            continue;
        }
        zox_remove(e, GenerateWear);
        byte first = 1;
        for (int j = 0; j + 1 < run->step; j++) {
            first &= !zox_has(stack->steps[j].node, ModelWearNode);
        }
        const StackRun s = { world, &stack->steps[run->step - 1], NULL, 0, e, stack };
        const wear_look look = wear_look_read(&s);
        wear_make(world, e, &body, &look, first);
    }
    zox_sys_on_end();
} zoxd_system(model_wear_system);
