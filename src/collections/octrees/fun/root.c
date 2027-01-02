// Root Traversal Functions

static inline byte octree_in_bounds(byte depth, byte3 position) {
    const ushort length = octree_size(depth);
    return position.x < length && position.y < length && position.z < length;
}

// which child a position (at the tree's depth) is in, below levels over it
static inline byte octree_index_at(byte3 position, byte below) {
    return byte3_octree_array_index((byte3) { position.x >> below & 1, position.y >> below & 1, position.z >> below & 1 });
}

// the node at a position, at depth, or the closed one over it (its value is its whole cube's); air without a tree or outside it
static inline octree_node get_octree(const octree_node* root, byte depth, byte3 position) {
    if (!root || !octree_in_bounds(depth, position)) {
        return octree_leaf(0);
    }
    octree_node node = *root;
    for (byte below = depth; below > 0 && octree_is_open(node); below--) {
        const byte index = octree_index_at(position, below - 1);
        if (below > 1 && octree_has_voxels(node)) {
            return octree_leaf(octree_voxels_at(node)->voxels[index][octree_index_at(position, below - 2)]);
        }
        node = octree_child(node, index);
    }
    return node;
}

static inline byte get_octree_value(const octree_node* root, byte depth, byte3 position) {
    return octree_value(get_octree(root, depth, position));
}

// opens down to depth and sets the value there, 0 if it can't
//  - inherit: what's opened on the way takes its parent's value, else 0
static inline byte set_octree_value(octree_node* node, byte depth, byte3 position, byte value, byte inherit) {
    if (!node || !octree_in_bounds(depth, position)) {
        return 0;
    }
    for (byte below = depth; below > 0; below--) {
        const byte index = octree_index_at(position, below - 1), opened = inherit ? octree_value(*node) : 0;
        if (below == 2 && octree_open_voxels(node, opened)) {
            octree_voxels_at(*node)->voxels[index][octree_index_at(position, 0)] = value;
            return 1;
        }
        if (below == 1 && octree_has_voxels(*node)) {
            // a lod coarser than its voxels: an eight that's alike is all set, another keeps its own
            if (!octree_is_open(octree_child(*node, index))) {
                memset(octree_voxels_at(*node)->voxels[index], value, octree_length);
            }
            return 1;
        }
        if (!octree_has_nodes(*node) && !octree_open(node, opened)) {
            return 0;
        }
        node = octree_child_at(node, index);
    }
    octree_set_value(node, value);
    return 1;
}

static inline byte3 byte3_offset_wrap(
    byte3 position,
    byte depth,
    sbyte3 offset,
    sbyte3 *chunk_offset)
{
    ushort size = octree_size(depth);
    sbyte3 result = {
        position.x + offset.x,
        position.y + offset.y,
        position.z + offset.z
    };
    chunk_offset->x = 0;
    chunk_offset->y = 0;
    chunk_offset->z = 0;
    if (result.x < 0) {
        chunk_offset->x = -1;
        result.x += size;
    } else if (result.x >= size) {
        chunk_offset->x = 1;
        result.x -= size;
    }
    if (result.y < 0) {
        chunk_offset->y = -1;
        result.y += size;
    } else if (result.y >= size) {
        chunk_offset->y = 1;
        result.y -= size;
    }
    if (result.z < 0) {
        chunk_offset->z = -1;
        result.z += size;
    } else if (result.z >= size) {
        chunk_offset->z = 1;
        result.z -= size;
    }
    return (byte3) {
        result.x,
        result.y,
        result.z
    };
}

// the min value of a node's leaves, an open node's own value is stale (set when it split), only its leaves count
static inline void octree_leaf_min(octree_node node, byte* min) {
    if (!octree_is_open(node)) {
        const byte value = octree_value(node);
        *min = value < *min ? value : *min;
        return;
    }
    for (byte i = 0; i < octree_length; i++) {
        octree_leaf_min(octree_child(node, i), min);
    }
}

static inline void octree_leaf_sum_above(octree_node node, byte floor, double volume, double* sum, double* weight) {
    if (!octree_is_open(node)) {
        const byte value = octree_value(node);
        if (value > floor) {
            *sum += value * volume;
            *weight += volume;
        }
        return;
    }
    for (byte i = 0; i < octree_length; i++) {
        octree_leaf_sum_above(octree_child(node, i), floor, volume / 8, sum, weight);
    }
}

// a node's light read coarser than its leaves (a coarse lod): its brighter leaves' mean, by their size, above its
//  darkest (the solid voxels' darklight in a light tree: the lit air it holds), its darkest if they're all that
//  - was their max: a coarse cell took its brightest voxel's light, its lod drew far brighter than the finer ones
//    (102 to 248 swapping to the coarsest), lights flashed as lods swapped (tst chunk_mesh_flicker)
static inline byte octree_lit_leaf_mean(octree_node node) {
    if (!octree_is_open(node)) {
        return octree_value(node);
    }
    byte min = 255;
    octree_leaf_min(node, &min);
    double sum = 0, weight = 0;
    octree_leaf_sum_above(node, min, 1, &sum, &weight);
    return weight > 0 ? (byte) (sum / weight + 0.5) : min;
}

static inline byte octree_max_leaf_value(octree_node node) {
    if (!octree_is_open(node)) {
        return octree_value(node);
    }
    byte max = 0;
    for (byte i = 0; i < octree_length; i++) {
        const byte value = octree_max_leaf_value(octree_child(node, i));
        max = value > max ? value : max;
    }
    return max;
}

// A tree's voxels at target depth written into a grid (length a side, x then y then z), for systems that
//  read most of a tree: one walk, then plain indexing (doc/modules/octrees.md)
//  - the tree's corner sits at origin in the grid, cells outside the grid are skipped (a neighbour's border slab)
//  - a closed node fills its whole cube, as get_octree reads it
//  - leaf_max: an open node at the target depth gives its lit leaves' mean (lights, octree_lit_leaf_mean), else its own value
//  - values: a cell is two bytes, what its node's value stands for (a chunk's blocks); NULL: a byte, the value as it is
//  - stop: no deeper than this (a neighbour drawn at a coarser lod), its nodes fill their cubes at target's scale
static inline void octree_fill_grid_stop(
    octree_node node,
    byte depth,
    byte target,
    int3 position,
    int3 origin,
    void* grid,
    const ushort* values,
    int length,
    byte leaf_max,
    byte stop)
{
    const int span = 1 << (target - depth);
    const int3 start = { origin.x + position.x * span, origin.y + position.y * span, origin.z + position.z * span };
    if (start.x >= length || start.y >= length || start.z >= length ||
        start.x + span <= 0 || start.y + span <= 0 || start.z + span <= 0)
    {
        return;
    }
    const byte inside = start.x >= 0 && start.y >= 0 && start.z >= 0 && start.x + span <= length && start.y + span <= length &&
        start.z + span <= length;
    if (octree_has_voxels(node) && target == depth + 2 && stop >= target && inside) {
        for (byte i = 0; i < octree_length * octree_length; i++) {
            const byte3 eight = octree_positions[i / octree_length], voxel = octree_positions[i % octree_length];
            const int at = ((start.x + eight.x * 2 + voxel.x) * length + start.y + eight.y * 2 + voxel.y) * length + start.z + eight.z * 2 + voxel.z;
            const byte value = octree_voxels_at(node)->voxels[i / octree_length][i % octree_length];
            if (values) {
                ((ushort*) grid)[at] = values[value];
            } else {
                ((byte*) grid)[at] = value;
            }
        }
        return;
    }
    if (depth < target && depth < stop && octree_is_open(node)) {
        for (byte i = 0; i < octree_length; i++) {
            octree_fill_grid_stop(octree_child(node, i), depth + 1, target,
                octree_child_position_int3(position, i), origin, grid, values, length, leaf_max, stop);
        }
        return;
    }
    const byte value = leaf_max ? octree_lit_leaf_mean(node) :
        octree_value(node);
    const ushort wide = values ? values[value] : value;
    if (span == 1) {        // in the grid, by the look above
        const int at = (start.x * length + start.y) * length + start.z;
        if (!values) {
            ((byte*) grid)[at] = value;
        } else {
            ((ushort*) grid)[at] = wide;
        }
        return;
    }
    const int x0 = start.x < 0 ? 0 : start.x, x1 = start.x + span > length ? length : start.x + span;
    const int y0 = start.y < 0 ? 0 : start.y, y1 = start.y + span > length ? length : start.y + span;
    const int z0 = start.z < 0 ? 0 : start.z, z1 = start.z + span > length ? length : start.z + span;
    for (int x = x0; x < x1; x++)
    for (int y = y0; y < y1; y++) {
        const int row = (x * length + y) * length;
        if (!values) {
            memset((byte*) grid + row + z0, value, z1 - z0);
            continue;
        }
        for (int z = z0; z < z1; z++) {
            ((ushort*) grid)[row + z] = wide;
        }
    }
}

static inline void octree_fill_grid(octree_node node, byte depth, byte target,
    int3 position, int3 origin, byte* grid, int length, byte leaf_max)
{
    octree_fill_grid_stop(node, depth, target, position, origin, grid, NULL, length, leaf_max, target);
}

// the box of a tree's voxels that are any, at target depth, low and high inclusive: 1 if it has some (from low over high: none yet)
//  - by its nodes, what's within the box found so far is passed by
static inline byte octree_filled_bounds(octree_node node, byte depth, byte target, int3 position, int3* low, int3* high) {
    const int span = 1 << (target - depth);
    const int3 from = int3_scale(position, span), to = int3_add(from, int3_single(span - 1));
    if (from.x >= low->x && from.y >= low->y && from.z >= low->z && to.x <= high->x && to.y <= high->y && to.z <= high->z) {
        return 1;
    }
    if (depth < target && octree_is_open(node)) {
        byte any = 0;
        for (byte i = 0; i < octree_length; i++) {
            any |= octree_filled_bounds(octree_child(node, i), depth + 1, target, octree_child_position_int3(position, i), low, high);
        }
        return any;
    }
    if (!octree_value(node)) {
        return 0;
    }
    *low = int3_min_each(*low, from);
    *high = int3_max_each(*high, to);
    return 1;
}

// a tree from a grid (octree_fill_grid's layout: x, then y, then z, length each), the other way round: a uniform cube
//  a leaf of its value, else its 8 built and joined (its own value 0). One pass, no walk a cell: a body's combine
//  wrote 400k voxels one walk each (doc/modules/octrees.md). high: the grid's 0 from it on (its data's bounds), a cube
//  past it a 0 leaf unread (a body fills a corner of its tree's cube)
static inline octree_node octree_from_grid(byte depth, byte target, int3 position, const byte* grid, int length, int3 high) {
    const int span = 1 << (target - depth);
    const int3 start = { position.x * span, position.y * span, position.z * span };
    if (start.x >= high.x || start.y >= high.y || start.z >= high.z) {
        return octree_leaf(0);
    }
    const byte value = grid[(start.x * length + start.y) * length + start.z];
    byte uniform = 1;
    for (int x = start.x; x < start.x + span && uniform; x++)
    for (int y = start.y; y < start.y + span && uniform; y++) {
        const byte* row = grid + (x * length + y) * length + start.z;
        for (int z = 0; z < span; z++) {
            if (row[z] != value) {
                uniform = 0;
                break;
            }
        }
    }
    if (uniform) {
        return octree_leaf(value);
    }
    octree_node kids[octree_length];
    for (byte i = 0; i < octree_length; i++) {
        kids[i] = octree_from_grid(depth + 1, target, octree_child_position_int3(position, i), grid, length, high);
    }
    return octree_join(kids, 0);
}

// the child of a node on the way to a place, bits above it (0 a voxel's own): places past a byte too, where octree_index_at can't go
static inline byte octree_index_on_way(int3 place, byte bit) {
    return (place.x >> bit & 1) | (place.y >> bit & 1) << 1 | (place.z >> bit & 1) << 2;
}

// for writing: the node of a tree at a place of a level, opened down to it, so a part built by itself can be put there
static inline octree_node* octree_open_to(octree_node* node, byte level, int3 place) {
    for (int bit = level - 1; bit >= 0; bit--) {
        if (!octree_has_nodes(*node) && !octree_open(node, octree_value(*node))) {
            return NULL;
        }
        node = octree_child_at(node, octree_index_on_way(place, bit));
    }
    return node;
}

static inline void octree_put(octree_node* root, byte level, int3 place, octree_node part) {
    octree_node* node = octree_open_to(root, level, place);
    if (node) {
        octree_collapse(node);
        *node = part;
    } else {
        octree_collapse(&part);
    }
}

// NOTE: Gets voxel from neighbouring chunk if position crosses boundary
//  - leaf_max: a node above the leaves (a coarse lod reading a detailed tree) gives its lit leaves' mean, not its own value
static inline byte octree_getv_nearby(
    const octree_node** octrees,
    spinlock** locks,
    byte3 position,
    byte depth,
    sbyte3 offset,
    byte oob_value,
    byte leaf_max)
{
    if (!octrees || depth >= 7) {
        return oob_value;
    }
    sbyte3 chunk_offset;
    const byte3 local_position = byte3_offset_wrap(position, depth, offset, &chunk_offset);
    const byte index = OCTREE_INDEX3(chunk_offset);
    const octree_node* root = octrees[index];
    spinlock* lock = locks[index];
    if (!root) {
        return oob_value;
    }
    if (!lock) {
        zox_loge("LOCK INVALID [%i]", index);
        return oob_value;
    }
    spin_lock_read(lock);
    const octree_node node = get_octree(root, depth, local_position);
    const byte value = leaf_max ? octree_lit_leaf_mean(node) : octree_value(node);
    spin_unlock_read(lock);
    return value;
}

// the node beside a position into *beside, from its neighbour past the edge; 0 if there's no neighbour there
// dir ordering:
// 0 -X
// 1 +X
// 2 -Y
// 3 +Y
// 4 -Z
// 5 +Z
static inline byte octree_get_adjacent(
    const octree_node* root,
    const octree_node** neighbors,
    byte dir,
    byte3 pos,
    byte depth,
    octree_node* beside)
{
    if (!root || dir > 5) {
        return 0;
    }
    const byte max = octree_size(depth) - 1;
    const byte positive = dir & 1;
    byte* coordinate = dir >> 1 == 0 ? &pos.x : dir >> 1 == 1 ? &pos.y : &pos.z;
    if (*coordinate == (positive ? max : 0)) {
        // Crossed into neighbour chunk
        root = neighbors ? neighbors[dir] : NULL;
        if (!root) {
            return 0;
        }
        *coordinate = positive ? 0 : max;
    } else {
        *coordinate += positive ? 1 : -1;
    }
    *beside = get_octree(root, depth, pos);
    return 1;
}
