// a chunk's heat, from its voxels and a few of the chunks' round it
#define navi_drop 4             // blocks: what it steps down is less, a drop past it is a ledge's
#define navi_warm_band 16       // blocks from where people live its warmth goes a step down
#define navi_warm_bands 4       // steps till it's gone
#define navi_warm_cell 4        // blocks: ground warm alike, so its nodes close

// what a voxel is to one who walks
#define navi_is_solid 1
#define navi_is_road 2
#define navi_is_door 4
#define navi_is_liquid 8
#define navi_is_fire 16

// the voxels it reads: the chunk's, one more to each side and over it (a head), and under it as deep as a drop from the lowest
//  ground its own air stands over
#define navi_side 1
#define navi_under (navi_drop * 2 - 1)

typedef struct {
    int length;         // blocks a side of its chunk
    int wide, tall;
    byte* kinds;
} NaviGround;

static inline byte* navi_kind(const NaviGround* ground, int x, int y, int z) {
    return &ground->kinds[((x + navi_side) * ground->wide + z + navi_side) * ground->tall + y + navi_under];
}

static byte navi_block_kind(ecs* world, entity block) {
    if (!zox_valid(block)) {
        return 0;
    }
    const byte collider = zox_has(block, BlockCollider) ? zox_getv(block, BlockCollider) : zox_block_solid;
    return (collider != zox_block_air && collider != zox_block_open ? navi_is_solid : 0) |
        (zox_has(block, BlockRoad) ? navi_is_road : 0) | (zox_has(block, BlockDoor) ? navi_is_door : 0) |
        (zox_has(block, BlockWaterLevel) ? navi_is_liquid : 0) | (zox_has(block, BlockFire) ? navi_is_fire : 0);
}

// a node's kind to all it covers of the voxels asked for, those under it alone where it isn't all alike
//  - at, size: where it is and how wide, from the chunk's corner, in its voxels: one of a coarser chunk covers more
static void navi_node_read(const NaviGround* ground, const VoxelNode* node, const byte* kinds, int3 at, int size, int3 from, int3 to) {
    from = (int3) { int_max(from.x, at.x), int_max(from.y, at.y), int_max(from.z, at.z) };
    to = (int3) { int_min(to.x, at.x + size), int_min(to.y, at.y + size), int_min(to.z, at.z + size) };
    if (from.x >= to.x || from.y >= to.y || from.z >= to.z) {
        return;
    }
    const VoxelNode* kids = size > 1 && node ? get_children_VoxelNode(node) : NULL;
    if (!kids) {
        for (int x = from.x; x < to.x; x++) for (int z = from.z; z < to.z; z++) {
            memset(navi_kind(ground, x, from.y, z), node ? kinds[node->value] : navi_is_solid, to.y - from.y);
        }
        return;
    }
    const int half = size / 2;
    for (byte i = 0; i < octree_length; i++) {
        const byte3 o = octree_positions[i];
        navi_node_read(ground, &kids[i], kinds, (int3) { at.x + o.x * half, at.y + o.y * half, at.z + o.z * half }, half, from, to);
    }
}

// its voxels' kinds, each octree read under its lock; those of a chunk not here or not made yet are solid: nothing is said of
//  them, and it's worked out again once they are
static void navi_ground_read(ecs* world, entity terrain, entity realm, int3 chunk_position, const NaviGround* ground) {
    const BlockLinks* blocks = zox_get(realm, BlockLinks);
    byte kinds[256];
    kinds[0] = 0;
    for (int i = 0; i < 255; i++) {
        kinds[i + 1] = i < blocks->length ? navi_block_kind(world, blocks->value[i]) : 0;
    }
    const ChunkLinks* chunks = zox_get(terrain, ChunkLinks);
    const int length = ground->length;
    int3 o;
    for (o.x = -1; o.x <= 1; o.x++) for (o.y = -1; o.y <= 1; o.y++) for (o.z = -1; o.z <= 1; o.z++) {
        const entity chunk = int3_hashmap_get(chunks->value, int3_add(chunk_position, o));
        const byte made = zox_valid(chunk) && zox_has(chunk, VoxelNode) && !zox_has(chunk, Generating);
        spinlock* lock = made ? zox_octree_lock(world, chunk) : NULL;
        zox_octree_read_begin(lock);
        navi_node_read(ground, made ? zox_get(chunk, VoxelNode) : NULL, kinds, int3_scale(o, length), length,
            (int3) { -navi_side, -navi_under, -navi_side }, (int3) { length + navi_side, length + 1, length + navi_side });
        zox_octree_read_end(lock);
    }
}

static inline byte navi_is_open(byte kind) {
    return !(kind & (navi_is_solid | navi_is_liquid));
}

// nothing to land on beside a place, less than a drop down
static inline byte navi_is_drop(const NaviGround* ground, int x, int y, int z) {
    for (int d = 0; d <= navi_drop; d++) {
        if (!navi_is_open(*navi_kind(ground, x, y - d, z))) {
            return 0;
        }
    }
    return 1;
}

// the heat of ground stood on at a place, warm what its distance to people leaves it
static byte navi_place_heat(const NaviGround* ground, int x, int y, int z, byte warm) {
    for (int dx = -1; dx <= 1; dx++) for (int dz = -1; dz <= 1; dz++) {
        if (*navi_kind(ground, x + dx, y, z + dz) & navi_is_fire) {
            return navi_cold;
        }
    }
    if (navi_is_drop(ground, x - 1, y, z) || navi_is_drop(ground, x + 1, y, z) ||
        navi_is_drop(ground, x, y, z - 1) || navi_is_drop(ground, x, y, z + 1)) {
        return navi_cold;
    }
    return *navi_kind(ground, x, y - 1, z) & navi_is_road || *navi_kind(ground, x, y, z) & navi_is_door ? navi_hot : warm;
}

// a column's heats, from under it up: liquid's cold, air has that of the ground under it
static void navi_column(const NaviGround* ground, int x, int z, byte warm, byte* heats) {
    int place = -navi_under;    // where it was last stood on
    byte heat = navi_none;
    for (int y = 1 - navi_drop; y < ground->length; y++) {
        const byte kind = *navi_kind(ground, x, y, z);
        if (kind & navi_is_solid) {
            heat = navi_none;
        } else if (kind & navi_is_liquid) {
            place = y;
            heat = navi_cold;
        } else if (*navi_kind(ground, x, y - 1, z) & navi_is_solid) {
            place = y;
            heat = *navi_kind(ground, x, y + 1, z) & navi_is_solid ? navi_none : navi_place_heat(ground, x, y, z, warm);
        }
        if (y >= 0) {
            heats[y] = y - place < navi_drop ? heat : navi_none;
        }
    }
}

// a node of its heats, closed where they're alike
static void navi_fill(NaviOctree* node, const byte* heats, int length, int3 at, int size) {
    const byte first = heats[(at.x * length + at.z) * length + at.y];
    byte alike = 1;
    for (int x = at.x; x < at.x + size && alike; x++) for (int z = at.z; z < at.z + size && alike; z++) {
        const byte* column = &heats[(x * length + z) * length];
        for (int y = at.y; y < at.y + size && alike; y++) {
            alike = column[y] == first;
        }
    }
    node->value = first;
    if (alike) {
        return;
    }
    open_one_NaviOctree(node);
    NaviOctree* kids = get_children_NaviOctree(node);
    const int half = size / 2;
    for (byte i = 0; i < octree_length; i++) {
        const byte3 o = octree_positions[i];
        navi_fill(&kids[i], heats, length, (int3) { at.x + o.x * half, at.y + o.y * half, at.z + o.z * half }, half);
    }
}

// how warm a place's ground is, by the blocks past where people live
static inline byte navi_warmth(float past) {
    const int band = (int) ceilf(past / navi_warm_band);
    return band >= navi_warm_bands ? navi_mild : navi_warm - (navi_warm - navi_mild) * band / navi_warm_bands;
}

// a chunk's heat; warm: that of its ground, a value each navi_warm_cell of columns
static void navi_build(ecs* world, entity terrain, entity realm, int3 chunk_position, byte depth, const byte* warm, NaviOctree* octree) {
    const int length = octree_size(depth), wide = length + navi_side * 2, tall = length + navi_under + 1;
    byte kinds[wide * wide * tall], heats[length * length * length];
    const NaviGround ground = { length, wide, tall, kinds };
    navi_ground_read(world, terrain, realm, chunk_position, &ground);
    for (int x = 0; x < length; x++) for (int z = 0; z < length; z++) {
        navi_column(&ground, x, z, warm[x / navi_warm_cell * (length / navi_warm_cell) + z / navi_warm_cell], &heats[(x * length + z) * length]);
    }
    navi_fill(octree, heats, length, int3_zero, length);
}
