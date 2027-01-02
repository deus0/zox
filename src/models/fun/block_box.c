// A box node's box and its round shape, for the kinds that draw in one (nod/box.c, sys/surface.c)

// a box node's voxels, lower up to upper, clipped to the cube: its Shape3Position and Shape3Size in u, a 16th of a
//  block, the cube "blocks" blocks a side; returns a block's voxels a side
static int block_box_bounds(ecs* world, const StackRun* s, byte depth, int3* lower, int3* upper) {
    const entity node = s->step->node;
    const int blocks = int_max(1, model_byte_input(s, zox_id(PinB)));
    const int length = octree_size(depth), block = length / blocks;
    const byte3 p = zox_getv(node, Shape3Position), size = zox_getv(node, Shape3Size);
    // u in voxels, scaled down under 16 voxels a block (depth 4's door, 8 a block), each side at least a voxel
    *lower = (int3) { p.x * block / 16, p.y * block / 16, p.z * block / 16 };
    *upper = (int3) { int_min(length, int_max(lower->x + 1, (p.x + size.x) * block / 16)),
        int_min(length, int_max(lower->y + 1, (p.y + size.y) * block / 16)),
        int_min(length, int_max(lower->z + 1, (p.z + size.z) * block / 16)) };
    return block;
}

// a box node's round shape (its "bulge" input), up its box from one end to the other, in voxels
typedef struct {
    float bulge;    // its middle's wider than its ends by this, under 0 it's a box
    float lean;     // it's tilted, further in z by this over its box's height, its ends square to it
} block_round;

// its middle in x and z where it's y high
static inline float2 block_round_middle(block_round round, int3 lower, int3 upper, int y) {
    const float at = (y + 0.5f - lower.y) / (upper.y - lower.y);
    return (float2) { (lower.x + upper.x) * 0.5f, (lower.z + upper.z - round.lean) * 0.5f + round.lean * at };
}

// how far along it p is, -1 its bottom end and 1 its top one: past them is out of it. Tilted, an end reaches its box by one edge
static inline float block_round_along(block_round round, int3 lower, int3 upper, int3 p) {
    const float high = (upper.y - lower.y) * 0.5f, wide = (upper.z - lower.z - round.lean) * 0.5f, slope = round.lean / (2 * high);
    const float y = p.y + 0.5f - lower.y - high, z = p.z + 0.5f - (lower.z + upper.z) * 0.5f;
    // a hair more, or one just at its end is in or out by rounding
    return (y + slope * z) / (fmaxf(0.5f, high * (1 + slope * slope) - wide * slope) + 0.001f);
}

static inline byte block_round_has(block_round round, int3 lower, int3 upper, int3 p) {
    const float up = block_round_along(round, lower, upper, p), narrow = round.bulge * up * up;
    const float2 middle = block_round_middle(round, lower, upper, p.y);
    const float x = (p.x + 0.5f - middle.x) / fmaxf(0.5f, (upper.x - lower.x) * 0.5f - narrow);
    const float z = (p.z + 0.5f - middle.y) / fmaxf(0.5f, (upper.z - lower.z - round.lean) * 0.5f - narrow);
    return fabsf(up) <= 1 && x * x + z * z <= 1;
}

// block a block's voxels a side
static inline block_round block_box_round(const StackRun* s, int block) {
    const byte* bulge = stack_input(s, zox_id(PinC), zox_id(ByteValue));
    return (block_round) { bulge ? *bulge * block / 16.0f : -1, model_byte_input(s, zox_id(PinD)) * block / 16.0f };
}
