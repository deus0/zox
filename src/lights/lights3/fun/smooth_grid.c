// A chunk's lights and voxels at a mesh's depth with a voxel of border from its 26 neighbours, flattened once a
//  mesh (octree_fill_grid): a face then indexes its 9 lights and 4 solids, it walked a tree and took a lock for
//  each (13 a face, thousands of faces a chunk), doc/modules/octrees.md
//  - smooth lighting (sys/build_smooth.c) and gpu meshing (fun/gpu.c, the shader reads the same grid) use it
typedef struct {
    voxel_borders borders;
    byte* lights;
    ushort* voxels;     // places in kinds, its own list (chunk_voxels_fill)
    ChunkBlocks kinds;
    int length;         // the chunk's voxels a side at depth, + 2
    byte present[27];   // which of the 27 chunks have lights, a missing one reads as past the world
    byte voxels_present[27];    // which have voxels, a missing one is air (gpu meshing culls faces into it)
    byte use_neighbor_depths;
    byte voxel_depths[27];      // a neighbour can draw just its root (depth 0)
    const LightOctree** block_lights;   // the 27's blocks' light (fetch_nearby_block_lights), NULL none
    byte block_apart;   // blocks' light kept in its own grid (block), else the brighter of it and the sky's in lights
    byte* block;        // blocks' light (block_apart), NULL while none of the 27 has any; 0 where none
} smooth_grid;

// a tree with light in it: not one closed node at darklight (blocks' light in a chunk without emitters)
static inline byte smooth_grid_lit(const LightOctree* lights) {
    return lights && (octree_is_open(*lights) || octree_value(*lights) > darklight);
}

#define smooth_grid_depth_max 5

static inline entity smooth_surface_voxel(
    const chunk_voxels* voxels,
    spinlock** locks,
    sbyte3 chunk,
    byte3 position,
    byte depth,
    sbyte3 offset)
{
    sbyte3 beside;
    const byte3 local = byte3_offset_wrap(position, depth, offset, &beside);
    chunk = sbyte3_add(chunk, beside);
    if (chunk.x < -1 || chunk.x > 1 || chunk.y < -1 || chunk.y > 1 || chunk.z < -1 || chunk.z > 1) {
        return 0;
    }
    const byte index = OCTREE_INDEX3(chunk);
    const chunk_voxels root = voxels[index];
    if (!root.tree || !locks[index]) {
        return 0;
    }
    spin_lock_read(locks[index]);
    const entity voxel = chunk_voxel(root, depth, local);
    spin_unlock_read(locks[index]);
    return voxel;
}

// An open light node read at a coarse lod: its air touching voxels, weighted by the area of each touching face.
// Air farther inside the coarse cell belongs to another surface; averaging it made the same floor change brightness
// with its lod. Cells without a touching surface keep the ordinary lit-leaf mean (open sky, or a node without voxels).
static inline void smooth_surface_light_leaves(
    LightOctree node,
    byte depth,
    byte3 position,
    sbyte3 chunk,
    const chunk_voxels* voxels,
    spinlock** voxels_locks,
    uint* sum,
    uint* weight)
{
    if (octree_is_open(node)) {
        for (byte i = 0; i < octree_length; i++) {
            smooth_surface_light_leaves(octree_child(node, i), depth + 1,
                octree_child_position(position, i), chunk, voxels,
                voxels_locks, sum, weight);
        }
        return;
    }
    const byte light = octree_value(node);
    if (light <= darklight || smooth_surface_voxel(voxels, voxels_locks, chunk, position, depth, sbyte3_zero)) {
        return;
    }
    const uint area = 1u << (2 * (smooth_grid_depth_max - depth));
    for (byte d = 0; d < 6; d++) {
        if (smooth_surface_voxel(voxels, voxels_locks, chunk, position, depth, neighbor_offsets[d])) {
            *sum += light * area;
            *weight += area;
        }
    }
}

static inline byte smooth_surface_light_node(
    LightOctree node,
    byte depth,
    byte3 position,
    sbyte3 chunk,
    const chunk_voxels* voxels,
    spinlock** voxels_locks)
{
    if (!octree_is_open(node)) {
        return octree_value(node);
    }
    uint sum = 0, weight = 0;
    smooth_surface_light_leaves(node, depth, position, chunk, voxels, voxels_locks, &sum, &weight);
    return weight ? (byte) ((sum + weight / 2) / weight) : octree_lit_leaf_mean(node);
}

static inline byte getv_nearby_surface_LightOctree(
    const LightOctree** lights,
    spinlock** lights_locks,
    const chunk_voxels* voxels,
    spinlock** voxels_locks,
    byte3 position,
    byte depth,
    sbyte3 offset,
    byte oob_value)
{
    sbyte3 chunk_offset;
    const byte3 local = byte3_offset_wrap(position, depth, offset, &chunk_offset);
    const byte index = OCTREE_INDEX3(chunk_offset);
    const LightOctree* root = lights[index];
    if (!root) {
        return oob_value;
    }
    spin_lock_read(lights_locks[index]);
    const byte light = smooth_surface_light_node(get_LightOctree(root, depth, local), depth, local, chunk_offset, voxels,
        voxels_locks);
    spin_unlock_read(lights_locks[index]);
    return light;
}

// Replace only open nodes at the target depth; closed nodes already fill their whole cell with one exact value.
static inline void smooth_grid_surface_fill(
    LightOctree node,
    byte depth,
    byte target,
    byte3 position,
    sbyte3 chunk,
    int3 origin,
    byte* grid,
    int length,
    const chunk_voxels* voxels,
    spinlock** voxels_locks)
{
    if (depth < target) {
        if (!octree_is_open(node)) {
            return;
        }
        for (byte i = 0; i < octree_length; i++) {
            smooth_grid_surface_fill(octree_child(node, i), depth + 1, target,
                octree_child_position(position, i), chunk, origin, grid,
                length, voxels, voxels_locks);
        }
        return;
    }
    if (!octree_is_open(node)) {
        return;
    }
    const int3 at = { origin.x + position.x, origin.y + position.y, origin.z + position.z };
    if (at.x < 0 || at.y < 0 || at.z < 0 || at.x >= length || at.y >= length || at.z >= length) {
        return;
    }
    grid[(at.x * length + at.y) * length + at.z] = smooth_surface_light_node(node, depth,
        position, chunk, voxels, voxels_locks);
}

static inline void smooth_grid_free(smooth_grid* grid) {
    free(grid->lights);
    free(grid->block);
    free(grid->borders.samples);
    dispose_ChunkBlocks(&grid->kinds);
}

// free it after (smooth_grid_free), filled or not
static inline byte smooth_grid_fill(
    smooth_grid* grid,
    const LightOctree** lights,
    spinlock** lights_locks,
    const chunk_voxels* voxels,
    spinlock** voxels_locks,
    byte depth)
{
    if (depth > smooth_grid_depth_max) {
        return 0;
    }
    const int size = octree_size(depth);
    grid->length = size + 2;
    const size_t cells = (size_t) grid->length * grid->length * grid->length;
    // a pad after each (calloc): gpu meshing uploads whole uints (gpu_mesh_grid_bytes, depth 0's 27 is 28)
    const size_t padded = (cells + 3) & ~(size_t) 3;
    grid->lights = calloc(padded, sizeof(byte) + sizeof(ushort));
    if (!grid->lights) {
        return 0;
    }
    grid->voxels = (ushort*) (grid->lights + padded);
    byte* block_temp = NULL;
    for (sbyte z = -1; z <= 1; z++)
    for (sbyte y = -1; y <= 1; y++)
    for (sbyte x = -1; x <= 1; x++) {
        const byte i = OCTREE_INDEX(x, y, z);
        const int3 origin = { x * size + 1, y * size + 1, z * size + 1 };
        grid->present[i] = lights[i] && lights_locks[i];
        if (grid->present[i]) {
            spin_lock_read(lights_locks[i]);
            octree_fill_grid(*lights[i], 0, depth, int3_zero, origin,
                grid->lights, grid->length, 1);
            smooth_grid_surface_fill(*lights[i], 0, depth,
                byte3_zero, (sbyte3) { x, y, z }, origin, grid->lights, grid->length, voxels, voxels_locks);
            // blocks' light (only chunks with some): its own grid, or the brighter of it and the sky's
            const LightOctree* glow = grid->block_lights ? grid->block_lights[i] : NULL;
            if (smooth_grid_lit(glow)) {
                byte** block_grid = grid->block_apart ? &grid->block : &block_temp;
                if (!*block_grid) {
                    *block_grid = calloc(padded, 1);
                }
                byte* block = *block_grid;
                if (block) {
                    octree_fill_grid(*glow, 0, depth, int3_zero, origin,
                        block, grid->length, 1);
                    smooth_grid_surface_fill(*glow, 0, depth,
                        byte3_zero, (sbyte3) { x, y, z }, origin, block, grid->length, voxels, voxels_locks);
                    if (!grid->block_apart) {
                        // the fill overwrites the chunk's clipped region, including its border cells
                        const int n = grid->length;
                        const int x0 = x < 0 ? 0 : origin.x, x1 = x > 0 ? n : origin.x + size;
                        const int y0 = y < 0 ? 0 : origin.y, y1 = y > 0 ? n : origin.y + size;
                        const int z0 = z < 0 ? 0 : origin.z, z1 = z > 0 ? n : origin.z + size;
                        for (int gx = x0; gx < x1; gx++)
                        for (int gy = y0; gy < y1; gy++)
                        for (int gz = z0; gz < z1; gz++) {
                            const int c = (gx * n + gy) * n + gz;
                            if (block[c] > grid->lights[c]) {
                                grid->lights[c] = block[c];
                            }
                        }
                    }
                }
            }
            spin_unlock_read(lights_locks[i]);
        }
    }
    free(block_temp);
    // its voxels, gpu meshing's fill (meshing3 sys/sides.c), each neighbour at the depth it draws
    byte stops[27];
    for (byte i = 0; i < 27; i++) {
        stops[i] = grid->use_neighbor_depths && i != OCTREE_INDEX(0, 0, 0) && grid->voxel_depths[i] < depth ?
            grid->voxel_depths[i] : depth;
    }
    const uint present = gpu_mesh_grid_fill(grid->voxels, &grid->kinds, NULL, voxels, voxels_locks, depth, stops, NULL, 0, NULL);
    for (byte i = 0; i < 27; i++) {
        grid->voxels_present[i] = (present >> i) & 1;
    }
    return grid->kinds.length || add_to_ChunkBlocks(&grid->kinds, 0);     // no chunk there: air alone
}

// Unloading a neighbour removes its geometry from the stream, but does not remove the terrain that
// shaded this face. Keep the one-cell lighting halo until the neighbour supplies fresh samples.
//  - in the cache: how many slots, the slots, then its own list of blocks (an entity each, two uints). A slot is a place in
//    that (bits 0-15), its light (16-23) and its blocks' light (24-31): a lamp's light at a chunk's edge kept too
static inline void smooth_grid_keep_border(smooth_grid* grid, GridBorderSamples* cache, uint previous) {
    const int n = grid->length;
    const int size = n - 2;
    const int samples = n * n * n - size * size * size;
    if (!cache->value || cache->value[0] != (uint) samples) {
        resize_GridBorderSamples(cache, 1 + samples);
        previous = 0;
    }
    if (!cache->value || cache->length <= samples) {
        return;
    }
    cache->value[0] = samples;
    uint* slots = cache->value + 1;
    const uint* list = slots + samples;
    int slot = 0;
    uint restored = 0;
    for (int x = 0; x < n; x++)
    for (int y = 0; y < n; y++) {
        const int dx = (x == n - 1) - (x == 0);
        const int dy = (y == n - 1) - (y == 0);
        // An interior column contributes only its two ends.
        const int stride = dx || dy ? 1 : n - 1;
        for (int z = 0; z < n; z += stride) {
            const int dz = (z == n - 1) - (z == 0);
            const byte j = OCTREE_INDEX(dx, dy, dz);
            const int i = (x * n + y) * n + z;
            if (!grid->present[j] && (previous & (1u << j))) {
                const uint sample = slots[slot];
                entity voxel;
                memcpy(&voxel, list + (sample & 65535) * 2, sizeof(entity));
                grid->voxels[i] = grid_block_place(&grid->kinds, voxel);
                grid->lights[i] = (sample >> 16) & 255;
                const byte block = sample >> 24;
                if (block && grid->block_apart && !grid->block) {
                    grid->block = calloc(((size_t) n * n * n + 3) & ~(size_t) 3, 1);
                }
                if (grid->block) {
                    grid->block[i] = block;
                }
                restored |= 1u << j;
            }
            slots[slot] = grid->voxels[i] | (grid->lights[i] << 16) | ((uint) (grid->block ? grid->block[i] : 0) << 24);
            slot++;
        }
    }
    for (byte j = 0; j < 27; j++) {
        grid->present[j] |= (restored >> j) & 1;
    }
    // its own list, only the blocks met in its slots: the grid's holds the whole of 27 chunks'
    ushort to[grid->kinds.length + 1];
    memset(to, 0, sizeof(to));
    entity met[grid->kinds.length + 1];
    met[0] = 0;
    int count = 1;
    for (int i = 0; i < samples; i++) {
        const ushort place = slots[i] & 65535;
        if (place && !to[place]) {
            met[count] = grid->kinds.value[place];
            to[place] = count++;
        }
        slots[i] = (slots[i] & ~65535u) | to[place];
    }
    resize_GridBorderSamples(cache, 1 + samples + count * 2);
    if (cache->length != 1 + samples + count * 2) {
        resize_GridBorderSamples(cache, 0);
        return;
    }
    memcpy(cache->value + 1 + samples, met, count * sizeof(entity));
}

// a mesh's borders with the 6 beside it, as cpu sides meet them (build_voxel_sides), after smooth_grid_fill (only its
//  voxels change, lights stay):
//  - drawn finer: use the same touching-layer and partial-face rules as the CPU mesh
//  - open (chunk_side_open, unsettled): its cells are air, every face into it shows
//  - materials: its realm's block_material_of, material: the mesh's
static inline void smooth_grid_borders(
    smooth_grid* grid,
    const chunk_voxels* voxels,
    spinlock** voxels_locks,
    byte depth,
    entity_table* materials,
    byte material)
{
    for (byte direction = 0; direction < 6; direction++) {
        const byte axis = direction / 2, positive = direction % 2;
        const sbyte s = positive ? 1 : -1;
        const byte j = OCTREE_INDEX(axis == 0 ? s : 0, axis == 1 ? s : 0, axis == 2 ? s : 0);
        const byte drawn = grid->voxel_depths[j];
        if (!grid->voxels_present[j] || drawn <= depth) {
            continue;
        }
        const byte open = drawn == chunk_side_open;
        if (!open) spin_lock_read(voxels_locks[j]);
        voxel_border_fill(grid->voxels, &grid->kinds, &grid->borders, voxels[j], depth, drawn, direction, materials, material);
        if (!open) {
            spin_unlock_read(voxels_locks[j]);
        }
    }
}

