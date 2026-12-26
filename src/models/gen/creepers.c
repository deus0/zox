// creepers over the sides a block holds (ModelJoins): walls, floors, ceilings and the corners between, creeper_cells a side
//  - they cross an edge of its cube where its place in the world says, a few of them not at all: the block on the edge's
//    other side reads the same place, so any two join and no two walls look alike. A shared model (no joins) crosses all 4
//    of its back's where its edges' seed says, the same on every model of that seed
//  - a side's stems wander in from its crossings to a middle of its own, shoots off them end where they like
//  - leaves in the shades' lighter half, on the stems and beside them; under a ceiling some hang down
#define creeper_cells 16
#define creeper_most 14         // the last cell in from its sides: those are its edges' alone

typedef struct {
    VoxelNode* voxels;
    byte depth;
    byte2 stems, leaves;        // their shades
    int3 turned[3];             // the model's axes in the world
    uint* random;
} Creepers;

typedef struct {
    byte side;
    byte is_stem[creeper_cells][creeper_cells];     // along its side's next two axes
} CreeperSide;

// a cell's voxels, more than one in a finer model: u and v along its side, out from it
static void creeper_cell(const Creepers* to, byte side, int2 at, int out, byte2 shades) {
    if (at.x < 0 || at.y < 0 || out < 0 || at.x >= creeper_cells || at.y >= creeper_cells || out >= creeper_cells) {
        return;
    }
    const byte axis = side / 2;
    int3 cell;
    *int3_axis(&cell, axis) = side % 2 ? creeper_cells - 1 - out : out;
    *int3_axis(&cell, (axis + 1) % 3) = at.x;
    *int3_axis(&cell, (axis + 2) % 3) = at.y;
    const int last = creeper_cells - 1;
    const int3 middle = int3_sub(int3_scale(cell, 2), int3_single(last));
    const int length = octree_size(to->depth), size = int_max(1, length / creeper_cells);
    int3 from;
    for (byte i = 0; i < 3; i++) {
        *int3_axis(&from, i) = (int3_dot(middle, to->turned[i]) + last) / 2 * length / creeper_cells;
    }
    const byte voxel = seed_next_range(to->random, shades.x, shades.y + 1);
    for (int i = 0; i < size; i++) for (int j = 0; j < size; j++) for (int k = 0; k < size; k++) {
        set_voxel_safe(to->voxels, to->depth, (byte3) { from.x + i, from.y + j, from.z + k }, voxel);
    }
}

// a stem from a cell to another, wandering, till it's there or meets one
static void creeper_stem(CreeperSide* side, int2 at, int2 to, uint* random) {
    side->is_stem[at.x][at.y] = 1;
    for (int step = 0; step < 48 && (at.x != to.x || at.y != to.y); step++) {
        const int2 off = { to.x - at.x, to.y - at.y };
        const byte is_x = seed_next_chance(random, 100 * int_abs(off.x) / (int_abs(off.x) + int_abs(off.y)));
        const byte strays = seed_next_chance(random, 35);
        const int way = strays ? (seed_next_chance(random, 50) ? 1 : -1) : is_x ? (off.x > 0) - (off.x < 0) : (off.y > 0) - (off.y < 0);
        int2 next = at;
        *(is_x != strays ? &next.x : &next.y) += way;
        next = (int2) { int_clamp(next.x, 1, creeper_most), int_clamp(next.y, 1, creeper_most) };
        const byte is_met = step > 1 && side->is_stem[next.x][next.y] == 1;
        side->is_stem[next.x][next.y] = 2;      // its own, not one it meets
        at = next;
        if (is_met) {
            break;
        }
    }
    for (int x = 0; x < creeper_cells; x++) for (int y = 0; y < creeper_cells; y++) {
        side->is_stem[x][y] = side->is_stem[x][y] != 0;
    }
}

// a stem's cell at random, from a place on: 0 if there's none
static byte creeper_pick(const CreeperSide* side, uint* random, int2* at) {
    const int start = seed_next_range(random, 0, creeper_cells * creeper_cells);
    for (int i = 0; i < creeper_cells * creeper_cells; i++) {
        const int cell = (start + i * 37) % (creeper_cells * creeper_cells);
        if (side->is_stem[cell / creeper_cells][cell % creeper_cells]) {
            *at = (int2) { cell / creeper_cells, cell % creeper_cells };
            return 1;
        }
    }
    return 0;
}

// a shoot off a stem: on ahead, turning now and then, ending in a leaf
static void creeper_shoot(const Creepers* to, CreeperSide* side) {
    static const int2 ways[4] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } };
    int2 at;
    if (!creeper_pick(side, to->random, &at)) {
        return;
    }
    byte way = seed_next_range(to->random, 0, 4);
    for (int left = seed_next_range(to->random, 3, 9); left; left--) {
        const int2 next = { at.x + ways[way].x, at.y + ways[way].y };
        if (next.x < 1 || next.y < 1 || next.x > creeper_most || next.y > creeper_most) {
            break;
        }
        at = next;
        side->is_stem[at.x][at.y] = 1;
        way = seed_next_chance(to->random, 35) ? (way + (seed_next_chance(to->random, 50) ? 1 : 3)) % 4 : way;
    }
    creeper_cell(to, side->side, at, 1, to->leaves);
}

// where its growth crosses the edge to another side, under 0 not at all
static int creeper_crossing(const ModelJoins* joins, uint edges, byte side, byte other) {
    if (!joins->joins) {
        uint random = seed_stream(edges, 3 - side / 2 - other / 2);
        return seed_next_range(&random, 3, creeper_most - 1);
    } else if (!(joins->joins >> block_edge(side, other) & 1)) {
        return -1;
    }
    uint random = position_seed(edges, int3_add(int3_scale(joins->place, 2), int3_add(block_side_way(side), block_side_way(other))));
    const byte is_crossed = seed_next_chance(&random, 72);
    return is_crossed ? seed_next_range(&random, 2, creeper_most) : -1;
}

static void creepers_leaves(const Creepers* to, const CreeperSide* side) {
    for (int x = 0; x < creeper_cells; x++) for (int y = 0; y < creeper_cells; y++) {
        if (!side->is_stem[x][y]) {
            continue;
        }
        creeper_cell(to, side->side, (int2) { x, y }, 0, to->stems);
        if (x < 1 || y < 1 || x > creeper_most || y > creeper_most) {
            continue;       // its sides are its edges' alone
        }
        if (seed_next_chance(to->random, 30)) {
            creeper_cell(to, side->side, (int2) { x, y }, 1, to->leaves);
        }
        if (seed_next_chance(to->random, 30)) {     // a leaf beside it, 1 to 4 cells
            const int across = seed_next_chance(to->random, 50) ? 1 : -1, up = seed_next_chance(to->random, 50) ? 1 : -1;
            const byte is_long = seed_next_chance(to->random, 60), is_wide = seed_next_chance(to->random, 40);
            for (byte i = 0; i < 4; i++) {
                const int2 at = { x + (i % 2 ? across : 0), y + (i / 2 ? up : 0) };
                const byte is_leaf = i == 1 || (i == 2 && is_long) || (i == 3 && is_wide);
                if (is_leaf && at.x > 0 && at.y > 0 && at.x <= creeper_most && at.y <= creeper_most) {
                    creeper_cell(to, side->side, at, 1, to->leaves);
                }
            }
        }
    }
}

// under a ceiling: a few hang down from its stems, thinning to a leaf
static void creepers_hang(const Creepers* to, const CreeperSide* side) {
    for (int left = seed_next_range(to->random, 0, 4); left; left--) {
        int2 at;
        if (!creeper_pick(side, to->random, &at) || at.x < 1 || at.y < 1 || at.x >= creeper_most || at.y >= creeper_most) {
            continue;
        }
        const int length = seed_next_range(to->random, 3, creeper_cells - 2);
        for (int down = 1; down < length; down++) {
            creeper_cell(to, side->side, at, down, down + 1 < length ? to->stems : to->leaves);
            if (seed_next_chance(to->random, 45)) {
                const int beside = seed_next_chance(to->random, 50) ? 1 : -1;
                const int2 leaf = seed_next_chance(to->random, 50) ? (int2) { at.x + beside, at.y } : (int2) { at.x, at.y + beside };
                creeper_cell(to, side->side, leaf, down, to->leaves);
            }
        }
    }
}

void build_vox_creepers(VoxelNode* voxels, byte depth, byte2 range, uint edges, const ModelJoins* joins, uint* random) {
    const byte middle = (range.x + range.y) / 2;
    Creepers to = { voxels, depth, { range.x, middle }, { middle, range.y }, .random = random };
    const float4 rotation = block_side_rotation(joins->side);
    const float3 axes[3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
    for (byte i = 0; i < 3; i++) {
        const float3 turned = float4_rotate_float3(rotation, axes[i]);
        to.turned[i] = (int3) { (int) roundf(turned.x), (int) roundf(turned.y), (int) roundf(turned.z) };
    }
    const uint held = joins->joins ? joins->joins : 1u << joins->side;
    for (byte i = 0; i < block_sides_count; i++) {
        if (!(held >> i & 1)) {
            continue;
        }
        CreeperSide side = { .side = i };
        const int2 hub = { seed_next_range(random, 4, 12), seed_next_range(random, 4, 12) };
        side.is_stem[hub.x][hub.y] = 1;
        for (byte other = 0; other < block_sides_count; other++) {
            const int across = other / 2 == i / 2 ? -1 : creeper_crossing(joins, edges, i, other);
            if (across >= 0) {
                const int end = other % 2 ? creeper_cells - 1 : 0;
                creeper_stem(&side, other / 2 == (i / 2 + 1) % 3 ? (int2) { end, across } : (int2) { across, end }, hub, random);
            }
        }
        for (int shoots = seed_next_range(random, 2, 5); shoots; shoots--) {
            creeper_shoot(&to, &side);
        }
        creepers_leaves(&to, &side);
        if (i == 3) {
            creepers_hang(&to, &side);
        }
    }
}
