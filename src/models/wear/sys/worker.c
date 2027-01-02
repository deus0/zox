#define wear_dye 2      // how deep its colour is in the skin: a part hanging by takes the first layer off (combine_parts_between)

// a graph's wear steps, on a flat grid of its body's flesh (chunks3's combine_flesh: each cell's part, an entry + 1), one after the
//  other: cloth hung on it, marks on that (marks.c)
//  - cloth: out from the skin it covers, then a sheet of it let fall round each limb and the trunk (tube.c), what's in it filled, so
//    the cloth and the body in it are one solid shape. Each cell is its nearest part's
//  - none by a part its own isn't joined to (an arm by the ribs, two legs): a voxel between them, as bodies' parts have
//  - the skin under it takes its colour, so where it had no room there's cloth to see all the same
typedef struct {
    const wear_body* body;
    const byte* flesh;
    byte* voxels;           // the model's, each cell's colour
    byte* parts;            // and part, 0 none
    byte* cloth;            // the step's own cloth, each cell's part, till it's laid on those
    byte* shaded;           // 1 under a fold of it, 2 a thread of its weave
    byte* threads;          // which thread round it each cell on its outside is, 1 to 4, 0 none told
    int3 size;
    int low[wear_entries_max], high[wear_entries_max];
    byte levels[wear_entries_max];      // how many parts each hangs from
    byte hang_pieces, hang_bones;       // what hangs of it (hang.c), 0 none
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

// the hips' entry + 1, 0 none
static byte wear_hips_entry(const wear_body* body) {
    byte hips = 0;
    for (int i = 0; i < body->count && !hips; i++) {
        hips = wear_part(body->slots[i]) == wear_hips ? i + 1 : 0;
    }
    return hips;
}

// what's under this row hangs: half way down the hips, so a leg that's lifted has its joint under it
static inline int wear_hang_top(const wear_body* body, byte hips) {
    return body->at[hips - 1].y + body->heights[hips - 1] / 2;
}

// legs of their own no more: what was theirs beside the hips is the hips'
static void wear_join_legs(wear_grid* g, byte hips) {
    const int bottom = g->body->at[hips - 1].y;
    int3 p;
    for (p.x = 0; p.x < g->size.x; p.x++)
    for (p.y = 0; p.y < g->size.y; p.y++)
    for (p.z = 0; p.z < g->size.z; p.z++) {
        byte* part = &g->cloth[wear_at(g, p)];
        if (*part && wear_part(g->body->slots[*part - 1]) == wear_leg) {
            *part = p.y >= bottom ? hips : 0;
        }
    }
}

#include "marks.c"
#include "tube.c"
#include "hang.c"

static inline byte wear_at_part(const wear_grid* g, int3 p) {
    const int i = wear_inside(g, p) ? wear_at(g, p) : -1;
    return i < 0 ? 0 : g->flesh[i] ? g->flesh[i] : g->parts[i] ? g->parts[i] : g->cloth[i];
}

// a voxel of cloth that sticks out (two sides of it at most on others) where two parts not joined to each other meet: its corners would
//  go with both, and tear
static byte wear_between(const wear_grid* g, int3 p) {
    byte sides = 0;
    for (byte d = 0; d < 6; d++) {
        sides += wear_at_part(g, int3_add(p, get_direction_int3(d))) != 0;
    }
    byte one = 0;
    for (int i = 0; i < 27 && sides <= 2; i++) {
        const byte part = wear_at_part(g, (int3) { p.x + i / 9 - 1, p.y + i / 3 % 3 - 1, p.z + i % 3 - 1 });
        if (part && one && !wear_joined(g->body, one, part)) {
            return 1;
        }
        one = part && part != g->cloth[wear_at(g, p)] ? part : one;
    }
    return 0;
}

// cloth by a part its own isn't joined to gives way: to flesh, to an earlier step's, to cloth of one that hangs from fewer parts, both of
//  as many. Its colour is kept for clothes under it (chunks3's combine_fit_place),
//  where it was by some of this one's: a sleeve by a coat's side, not by a leg where the coat is cut away
static void wear_part_ways(wear_grid* g) {
    const int cells = g->size.x * g->size.y * g->size.z;
    byte* gives = calloc(cells + 1, 1);
    byte* beside = calloc(cells + 1, 1);
    int3 p;
    for (p.x = 0; p.x < g->size.x; p.x++)
    for (p.y = 0; p.y < g->size.y; p.y++)
    for (p.z = 0; p.z < g->size.z; p.z++) {
        const int i = wear_at(g, p);
        const byte part = g->cloth[i];
        gives[i] = part && ((g->parts[i] && !wear_joined(g->body, part, g->parts[i])) || wear_between(g, p));
        for (byte d = 0; d < 6 && part; d++) {
            const int3 q = int3_add(p, get_direction_int3(d));
            if (!wear_inside(g, q)) {
                continue;
            }
            const int j = wear_at(g, q);
            const byte other = wear_at_part(g, q);
            if (other && !wear_joined(g->body, part, other) && (g->flesh[j] || g->parts[j] || g->levels[part - 1] >= g->levels[other - 1])) {
                gives[i] = 1;
                beside[i] |= g->voxels[j] || g->cloth[j] || (g->flesh[j] && wear_covers(g, g->flesh[j], q.y));
            }
        }
    }
    for (int i = 0; i < cells; i++) {
        g->cloth[i] = gives[i] ? (g->parts[i] || !beside[i] ? 0 : wear_given) : g->cloth[i];
    }
    free(gives);
    free(beside);
}

// the step's cloth onto the model's, with the skin under it
static void wear_lay(wear_grid* g, const wear_look* look) {
    int3 p;
    for (p.x = 0; p.x < g->size.x; p.x++)
    for (p.y = 0; p.y < g->size.y; p.y++)
    for (p.z = 0; p.z < g->size.z; p.z++) {
        const int i = wear_at(g, p);
        const byte part = g->cloth[i] ? g->cloth[i] : wear_skin(g, p, wear_dye);
        if (part) {
            g->voxels[i] = g->cloth[i] && g->shaded[i] == 1 && look->shade ? look->shade : g->cloth[i] && g->shaded[i] == 2 && look->thread ? look->thread : look->voxel;
            g->parts[i] = part == wear_given ? 0 : part;
        }
    }
}

static void wear_make(wear_grid* g, const StackRun* s) {
    const wear_body* body = g->body;
    const wear_look look = wear_look_read(s);
    const int reach = wear_reach(look.loose);
    memset(g->cloth, 0, (size_t) g->size.x * g->size.y * g->size.z);
    memset(g->shaded, 0, (size_t) g->size.x * g->size.y * g->size.z);
    wear_rows(body, &look, g->low, g->high);
    if (reach > 0) {
        wear_grow(g, reach);
        const byte hips = look.joined ? wear_hips_entry(body) : 0;
        if (hips) {
            wear_join_legs(g, hips);
        }
        wear_drape(g, s, &look, hips);
        wear_part_ways(g);
    }
    for (int i = 0; i < body->count && look.joined; i++) {
        if (wear_part(body->slots[i]) == wear_leg) {
            g->high[i] = g->low[i] - 1;       // (nor their skin)
        }
    }
    wear_lay(g, &look);
}

// the grid's cells from the model's octrees (read), or onto them
static void wear_octrees(ecs* world, wear_grid* g, entity model, byte read) {
    const byte depth = zox_getv(model, NodeDepth);
    const int length = octree_size(depth);
    const size_t volume = (size_t) length * length * length;
    byte* voxels = calloc(volume, 1);
    byte* parts = calloc(volume, 1);
    spinlock* lock = zox_octree_lock(world, model);
    zox_octree_lock_begin(lock);
    VoxelNode* tree = zox_getm(model, VoxelNode);
    BoneNode* bones = zox_getm(model, BoneNode);
    if (read) {
        octree_fill_grid(*tree, 0, depth, int3_zero, int3_zero, voxels, length, 0);
        octree_fill_grid(*bones, 0, depth, int3_zero, int3_zero, parts, length, 0);
    }
    int3 p;
    for (p.x = 0; p.x < g->size.x && p.x < length; p.x++)
    for (p.y = 0; p.y < g->size.y && p.y < length; p.y++)
    for (p.z = 0; p.z < g->size.z && p.z < length; p.z++) {
        const int i = wear_at(g, p);
        const size_t at = ((size_t) p.x * length + p.y) * length + p.z;
        if (read) {
            g->voxels[i] = voxels[at];
            g->parts[i] = parts[at] > g->body->count ? wear_hips_entry(g->body) : parts[at];      // (not hung yet)
        } else {
            voxels[at] = g->voxels[i];
            parts[at] = g->parts[i];
        }
    }
    if (!read) {
        collapse_VoxelNode(tree);
        collapse_BoneNode(bones);
        *tree = octree_from_grid(0, depth, int3_zero, voxels, length, int3_single(length));
        *bones = octree_from_grid(0, depth, int3_zero, parts, length, int3_single(length));
    }
    zox_octree_lock_end(lock);
    free(voxels);
    free(parts);
}

// the steps of a model's run from the one it waits for to the last such in a row; how many
//  - one at a time where each is shown (StackSnapshots)
static int wear_steps(ecs* world, entity model, const GraphStack* stack, int from, const wear_body* body) {
    int count = 1, reach = 0;
    while (!zox_has(model, StackSnapshots) && from + count < stack->count && wear_node(world, stack->steps[from + count].node)) {
        count++;
    }
    byte first = 1;
    for (int i = 0; i < from; i++) {
        first &= !wear_node(world, stack->steps[i].node);
    }
    for (int i = from; i < from + count; i++) {
        const StackRun s = { world, &stack->steps[i], NULL, 0, model, stack };
        const wear_look look = wear_look_read(&s);
        reach = zox_has(s.step->node, ModelWearNode) ? int_max(reach, wear_look_room(&look)) : reach;
    }
    wear_grid g = { .body = body };
    byte* flesh = combine_flesh(world, model, (int3) { reach, wear_room_over(), reach }, &g.size);
    const size_t cells = (size_t) g.size.x * g.size.y * g.size.z + 1;
    g.flesh = flesh;
    g.cloth = calloc(cells, 1);
    g.shaded = calloc(cells, 1);
    g.threads = calloc(cells, 1);
    g.voxels = calloc(cells, 1);
    g.parts = calloc(cells, 1);
    for (int i = 0; i < body->count; i++) {
        for (byte part = body->parents[i]; part && g.levels[i] < body->count; part = body->parents[part - 1]) {
            g.levels[i]++;
        }
    }
    if (!first) {       // (a run again starts with none)
        wear_octrees(world, &g, model, 1);
    }
    for (int i = from; i < from + count; i++) {
        const StackRun s = { world, &stack->steps[i], NULL, 0, model, stack };
        if (zox_has(s.step->node, ModelWearNode)) {
            wear_make(&g, &s);
        } else if (zox_has(s.step->node, ModelPartNode)) {
            wear_mark_part(world, &g, &s);
        } else if (zox_has(s.step->node, ModelEdgeNode)) {
            wear_mark_edge(&g, &s);
        } else {
            g.hang_pieces = model_byte_input(&s, zox_id(PinWearPieces));
            g.hang_bones = model_byte_input(&s, zox_id(PinWearBones));
        }
    }
    wear_hang(world, &g, model);
    wear_octrees(world, &g, model, 0);
    free(g.cloth);
    free(g.shaded);
    free(g.threads);
    free(g.voxels);
    free(g.parts);
    free(flesh);
    return count;
}

// waits for the parts it's made round (a finer Block Res makes them again)
void model_wear_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ModelRun);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(ModelRun, run);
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
        run->step += wear_steps(world, e, stack, run->step - 1, &body) - 1;
    }
    zox_sys_on_end();
} zoxd_system(model_wear_system);
