// A byte plane only for directions with partially exposed faces. Group the fine samples by
// coarse cell so its k*k samples are contiguous. Zero means the coarse face stays whole.
typedef struct {
    byte* samples;
    uint length;
    uint plane[6]; // high bits: byte offset + 1; low four bits: neighbour depth minus mesh depth
} voxel_borders;

static inline const byte* voxel_border_tile(const voxel_borders* borders, byte d, int size, int x, int y, int z, int* k) {
    *k = 1;
    const uint plane = borders->plane[d];
    if (!plane) return NULL;
    const int axis = d / 2;
    const int normal = axis == 0 ? x : axis == 1 ? y : z;
    if (normal != ((d & 1) ? size - 1 : 0)) return NULL;
    const int span = 1 << (plane & 15);
    const int cell = (axis == 0 ? y : x) * size + (axis == 2 ? y : z);
    const byte* tile = borders->samples + (plane >> 4) - 1 + cell * span * span;
    if (!tile[0]) return NULL;
    *k = span;
    return tile;
}

// Face vertices in CPU mesh order are (0,0), (0,1), (1,1), (1,0) on the two tangent axes.
static inline float2 voxel_subface_corner(int tile, int span, byte corner) {
    return (float2) {
        (tile / span + (corner >= 2)) / (float)span,
        (tile % span + (corner == 1 || corner == 2)) / (float)span
    };
}

// Called with the neighbour tree locked. Closed nodes and uniformly covered cells use the
// ordinary padded grid. A partial tile stores 1 for hidden and 2 for visible.
static inline void voxel_border_fill(ushort* grid, ChunkBlocks* kinds, voxel_borders* borders, chunk_voxels voxels,
    byte depth, byte drawn, byte d, entity_table* materials, byte material)
{
    const int size = 1 << depth, length = size + 2;
    const byte axis = d / 2, positive = d & 1, a = axis == 0 ? 1 : 0, b = axis == 2 ? 1 : 2;
    const int k = drawn == 255 ? 1 : 1 << (drawn - depth);
    ushort places[chunk_places_max];     // its blocks' in the grid's list
    if (drawn != 255) {
        grid_places_of(voxels, kinds, places);
    }
    const int inward = (positive ? -1 : 1) * (axis == 0 ? length * length : axis == 1 ? length : 1);
    for (int u = 0; u < size; u++) for (int v = 0; v < size; v++) {
        int p[3];
        p[a] = u;
        p[b] = v;
        p[axis] = positive ? size : -1;
        ushort* cell = grid + ((p[0] + 1) * length + p[1] + 1) * length + p[2] + 1;
        if (drawn == 255) {
            *cell = 0;
            continue;
        }
        p[axis] = positive ? 0 : size - 1;
        const VoxelNode node = get_VoxelNode(voxels.tree, depth, (byte3){p[0], p[1], p[2]});
        if (!octree_is_open(node)) {
            *cell = places[octree_value(node)];
            continue;
        }
        p[axis] = positive ? 0 : k - 1;
        int hidden = 0;
        ushort value = 0;
        byte samples[k * k];
        for (int i = 0; i < k * k; i++) {
            p[a] = i / k;
            p[b] = i % k;
            value = places[octree_value(get_VoxelNode(&node, drawn - depth, (byte3){p[0], p[1], p[2]}))];
            const byte hides = block_material_hides(entity_table_get(materials, kinds->value[value]), material);
            hidden += hides;
            samples[i] = hides ? 1 : 2;
        }
        *cell = hidden == k * k ? value : 0;
        if (!hidden || hidden == k * k || !cell[inward]) continue;
        if (!borders->plane[d]) {
            const uint bytes = size * size * k * k;
            byte* grown = realloc(borders->samples, borders->length + bytes);
            if (!grown) continue;
            borders->samples = grown;
            memset(grown + borders->length, 0, bytes);
            borders->plane[d] = ((borders->length + 1) << 4) | (drawn - depth);
            borders->length += bytes;
        }
        memcpy(borders->samples + (borders->plane[d] >> 4) - 1 + (u * size + v) * k * k, samples, k * k);
    }
}
