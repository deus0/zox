// a clinging block (BlockClinging: vines) lies on what's round it, any of 6 sides, and joins others of its kind
//  - its block data: its side's way (block_pointing: 1 + axis * 2 + (1 along +axis)), what its shared model lies on;
//    then, where a world is made with them, 3 bytes of joins
//  - joins: a bit a side it holds (0 to 5, a way less 1), then a bit an edge of its cube (12) its growth can cross:
//    onto the next side it holds (an inside corner), onto the block beside it, or round to the one past a corner
#define block_sides_count 6

static inline int3 block_side_way(byte side) {
    int3 way = int3_zero;
    *int3_axis(&way, side / 2) = side % 2 ? 1 : -1;
    return way;
}

// the edge between two sides, of different axes: a bit of joins
static inline byte block_edge(byte side, byte other) {
    const byte along = 3 - side / 2 - other / 2;    // the axis it runs on
    const byte first = side / 2 == (along + 1) % 3 ? side : other, second = first == side ? other : side;
    return block_sides_count + along * 4 + first % 2 + 2 * (second % 2);
}

// a model's back (-z) turned to a side
static inline float4 block_side_rotation(byte side) {
    return side == 2 ? quaternion_from_axis_angle((float3) { 1, 0, 0 }, -(float) M_PI * 0.5f) :
        side == 3 ? quaternion_from_axis_angle((float3) { 1, 0, 0 }, (float) M_PI * 0.5f) :
        block_direction_rotation(side == 4 ? 0 : side == 5 ? 2 : side == 0 ? 1 : 3);
}

// what's round a block: 0 nothing, 1 something to hold, 2 one of its kind; [13] itself
static inline byte block_around(const byte around[27], int3 way) {
    return around[(way.x + 1) * 9 + (way.y + 1) * 3 + way.z + 1];
}

uint block_joins(const byte around[27]) {
    uint joins = 0;
    for (byte side = 0; side < block_sides_count; side++) {
        const byte beside = block_around(around, block_side_way(side));
        joins |= (uint) (beside == 1) << side;
        for (byte other = 0; beside == 1 && other < block_sides_count; other++) {
            if (other / 2 == side / 2) {
                continue;
            }
            const byte next = block_around(around, block_side_way(other));
            const byte past = block_around(around, int3_add(block_side_way(side), block_side_way(other)));
            const byte is_joined = next == 1 || (next == 2 && past == 1) || past == 2;
            joins |= (uint) is_joined << block_edge(side, other);
        }
    }
    return joins;
}

// its data: the side its shared model lies on (a wall first, then what's over it), and its joins
void set_block_joins(BlockDatas* datas, byte3 position, uint joins) {
    const byte order[block_sides_count] = { 0, 1, 4, 5, 3, 2 };
    for (byte i = 0; i < block_sides_count; i++) {
        if (joins >> order[i] & 1) {
            set_block_data_bytes(datas, position, (byte[]) { 1 + order[i], joins, joins >> 8, joins >> 16 }, 4);
            return;
        }
    }
}

// the side it lies on, and its joins: 0 without them (placed by hand)
static inline byte get_block_joins(const BlockDatas* datas, byte3 position, uint* joins) {
    byte length;
    const byte* data = get_block_data_bytes(datas, position, &length);
    *joins = data && length == 4 ? data[1] | (uint) data[2] << 8 | (uint) data[3] << 16 : 0;
    return data && length && data[0] && data[0] <= block_sides_count ? data[0] - 1 : 4;
}
