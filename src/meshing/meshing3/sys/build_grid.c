// A textured chunk mesh from a voxel grid (doc/plans/chunks_refactor.md, phase 2): the game's cpu meshing, and its
//  smooth lights' faces (lights3/sys/build_smooth.c), in the same order
//  - the grid: the chunk's voxels at the mesh's depth, a voxel of border from its 6 neighbours, each at the
//    prepared mesh's explicit MeshBorderDepths when it has a plan, else at the depth it shows (chunk_border_depth)
//  - which faces show is the gpu mesher's rule (fun/gpu_mesh.c face_shows): a voxel of the mesh's
//    material, beside one that doesn't hide it (block_material_hides); into a missing chunk only its top
//  - faces are written as build_textured.c writes them: the same corners, uvs and lowered tops (flowing water)
//  - a cell is a place in the grid's own list of the blocks in it (kinds, chunk_voxels_fill)
typedef struct {
    ushort* voxels;     // the caller's buffer (voxel_grid_bytes): a system keeps one for its run, not a mesh
    ChunkBlocks kinds;  // its own, freed with it (voxel_grid_free)
    int length;         // the chunk's voxels a side at the depth, + 2
    voxel_borders borders;
    byte present[6];    // which neighbours there are, by direction
    // of each of its kinds: its mesh draws it, it hides its faces. After its voxels in the buffer
    byte* drawn;
    byte* hides;
} voxel_grid;

#define voxel_grid_kinds_most (7 * chunk_places_max)    // a chunk's and its 6 neighbours'

// how many cells a grid at depth has
static inline size_t voxel_grid_cells(byte depth) {
    const size_t length = octree_size(depth) + 2;
    return length * length * length;
}

// the bytes a grid at depth needs
static inline size_t voxel_grid_bytes(byte depth) {
    return voxel_grid_cells(depth) * sizeof(ushort) + voxel_grid_kinds_most * 2;
}

static inline void voxel_grid_free(voxel_grid* grid) {
    free(grid->borders.samples);
    dispose_ChunkBlocks(&grid->kinds);
}

static inline int voxel_grid_index(int length, int x, int y, int z) {
    return ((x + 1) * length + y + 1) * length + z + 1;
}

// fills a grid at depth: the chunk, then each neighbour's layer touching it, at the depth it draws
//  - drawn coarser: its nodes fill the cells (octree_fill_grid_stop)
//  - drawn finer: sample the touching layer at its drawn depth and keep partial tiles
//  - unsettled (255): air, every face into it shows
static inline void voxel_grid_fill(voxel_grid* grid, ushort* buffer, chunk_voxels voxels, const chunk_voxels* neighbors,
    const byte* neighbor_depths, byte depth, entity_table* materials, byte material)
{
    const int size = octree_size(depth);
    grid->length = size + 2;
    grid->voxels = buffer;
    grid->kinds = (ChunkBlocks) { 0 };
    grid->borders = (voxel_borders){0};
    const size_t cells = voxel_grid_cells(depth);
    memset(grid->voxels, 0, cells * sizeof(ushort));
    chunk_voxels_fill(voxels, depth, depth, (int3) { 1, 1, 1 }, grid->voxels, grid->length, &grid->kinds);
    for (byte d = 0; d < 6; d++) {
        grid->present[d] = neighbors[d].tree != NULL;
        if (!neighbors[d].tree) {
            continue;
        }
        const int3 offset = move_position(int3_zero, d);
        const int3 origin = { offset.x * size + 1, offset.y * size + 1, offset.z * size + 1 };
        const byte drawn = neighbor_depths[d];
        const byte open = drawn == 255;
        const byte stop = !open && drawn < depth ? drawn : depth;
        chunk_voxels_fill(neighbors[d], depth, stop, origin, grid->voxels, grid->length, &grid->kinds);
        if (drawn <= depth) {
            continue;
        }
        voxel_border_fill(buffer, &grid->kinds, &grid->borders, neighbors[d], depth, drawn, d, materials, material);
    }
    grid->drawn = (byte*) (buffer + cells);
    grid->hides = grid->drawn + voxel_grid_kinds_most;
    grid->drawn[0] = grid->hides[0] = 0;
    for (int kind = 1; kind < grid->kinds.length; kind++) {
        const byte is = entity_table_get(materials, grid->kinds.value[kind]);
        grid->drawn[kind] = is == material;
        grid->hides[kind] = block_material_hides(is, material);
    }
}

// the faces a grid voxel shows, a bit a direction, 0 if its mesh doesn't draw it: beside a voxel that doesn't hide
//  it, into a missing chunk only its top; i its cell (voxel_grid_index)
static inline byte voxel_grid_shows(const voxel_grid* grid, int size, int i, int x, int y, int z) {
    const ushort* voxels = grid->voxels;
    if (!grid->drawn[voxels[i]]) {
        return 0;
    }
    // a neighbour's cell from a voxel's, by direction (left, right, down, up, back, front)
    const int length = grid->length;
    const int step[6] = { -length * length, length * length, -length, length, -1, 1 };
    int hidden = 0;
    for (byte d = 0; d < 6; d++) {
        hidden |= grid->hides[voxels[i + step[d]]] << d;
    }
    byte shows = hidden ^ 63;
    if (x == 0 || y == 0 || z == 0 || x == size - 1 || y == size - 1 || z == size - 1) {
        const byte edge[6] = { x == 0, x == size - 1, y == 0, y == size - 1, z == 0, z == size - 1 };
        for (byte d = 0; d < 6; d++) {
            if (edge[d] && !grid->present[d]) {
                shows = (shows & ~(1 << d)) | ((d == direction_up) << d);
            }
        }
    }
    return shows;
}

// a chunk's grid at depth for a material's mesh (materials: its realm's block_material_of): its 6 neighbours at the depths
//  they draw (chunk_border_depth: the depth each shows), every tree locked while it's read (zox_lock_voxel_trees); buffer is the
//  system's (voxel_grid_buffer), free the grid after (voxel_grid_free)
static inline void chunk_voxel_grid(ecs* world, entity chunk, entity mesh, byte depth, entity_table* materials, byte material,
    ushort* buffer, voxel_grid* grid) {
    const ChunkNeighbors* neighbors = zox_get(chunk, ChunkNeighbors);
    const MeshBorderDepths* planned = zox_valid(mesh) && zox_has(mesh, MeshBorderDepths) ? zox_get(mesh, MeshBorderDepths) : NULL;
    chunk_voxels neighbor_voxels[6];
    spinlock* neighbor_locks[6];
    byte neighbor_depths[6];
    for (byte j = 0; j < 6; j++) {
        const entity neighbor = neighbors->value[j];
        neighbor_voxels[j] = (chunk_voxels) { NULL };
        neighbor_locks[j] = NULL;
        neighbor_depths[j] = 0;
        if (!zox_valid(neighbor) || !zox_has(neighbor, VoxelNode) || !zox_has(neighbor, NodeDepth)) {
            continue;
        }
        neighbor_depths[j] = planned ? planned->value[j] : chunk_border_depth(world, neighbor);
        neighbor_voxels[j] = chunk_voxels_of(world, neighbor);
        neighbor_locks[j] = &(zox_getm(neighbor, VoxelNodeLock)->value);
    }
    if (zox_valid(mesh) && zox_has(mesh, MeshBuiltBorder)) {
        MeshBuiltBorder* built = zox_getm(mesh, MeshBuiltBorder);
        for (byte j = 0; j < 6; j++) {
            built->value[j] = neighbor_voxels[j].tree ? neighbor_depths[j] : chunk_side_open;
        }
    }
#ifdef zox_tests
    if (zox_valid(mesh) && zox_has(mesh, TestMeshBuiltRevisions)) {
        TestMeshBuiltRevisions* built_revisions = zox_getm(mesh, TestMeshBuiltRevisions);
        for (byte j = 0; j < 6; j++) {
            built_revisions->value[j] = chunk_draw_revision(world, neighbors->value[j]);
        }
        zox_setm(mesh, TestMeshBuiltFrame, zox_run_count);
        zox_setm(mesh, TestMeshBuiltPlanned, planned != NULL);
    }
#endif
    spinlock* locked[7];
    const byte locked_count = zox_read_voxel_trees(&(zox_getm(chunk, VoxelNodeLock)->value), neighbor_locks, locked);
    voxel_grid_fill(grid, buffer, chunk_voxels_of(world, chunk), neighbor_voxels, neighbor_depths, depth, materials, material);
    zox_octree_locks_read_end(locked, locked_count);
    // voxels drawn by entities of their own (fun/drawn.c): its, and its neighbours' in its border
    const int size = octree_size(depth);
    voxel_grid_hide_drawn(world, chunk, (int3) { 1, 1, 1 }, depth, grid->voxels, grid->length);
    for (byte j = 0; j < 6; j++) {
        if (neighbor_voxels[j].tree) {
            const int3 offset = move_position(int3_zero, j);
            voxel_grid_hide_drawn(world, neighbors->value[j], (int3) { offset.x * size + 1, offset.y * size + 1,
                offset.z * size + 1 }, depth, grid->voxels, grid->length);
        }
    }
}

// a system's grid buffer grown to fit depth (it keeps one for its run, freed at its end)
static inline ushort* voxel_grid_buffer(ushort* buffer, size_t* size, byte depth) {
    const size_t bytes = voxel_grid_bytes(depth);
    if (*size < bytes) {
        free(buffer);
        buffer = malloc(bytes);
        *size = buffer ? bytes : 0;
    }
    return buffer;
}

// a voxel's height in eighths (flowing water's level), 0 full
static inline byte voxel_grid_eighths(const terrain_build_data data, entity voxel) {
    return data.levels ? entity_table_get(data.levels, voxel) % zox_water_level_source : 0;
}

// its top, 0 to 1
static inline float voxel_grid_top(const terrain_build_data data, entity voxel) {
    const byte eighths = voxel_grid_eighths(data, voxel);
    return eighths ? eighths / (float) zox_water_level_source : 1;
}

// steps: a side hidden by the material's own (water hides water) shows the part over a lower neighbour's top, from its
//  top up to this one's (a source beside flowing water: its side over the flow was left open, you saw into it)
static inline void build_textured_grid_steps(const voxel_grid* grid, terrain_build_data data, int i, const float2* uvs,
    byte shows, float3 positionf, float voxel_scale)
{
    const int length = grid->length;
    const int step[6] = { -length * length, length * length, -length, length, -1, 1 };
    const byte sides[4] = { direction_left, direction_right, direction_back, direction_front };
    const float top = voxel_grid_top(data, grid->kinds.value[grid->voxels[i]]);
    for (byte s = 0; s < 4; s++) {
        const byte d = sides[s];
        const ushort neighbour = grid->voxels[i + step[d]];
        if (((shows >> d) & 1) || !grid->drawn[neighbour]) {
            continue;
        }
        const float below = voxel_grid_top(data, grid->kinds.value[neighbour]);
        if (below >= top) {
            continue;
        }
        float3 vertices[4];
        for (byte k = 0; k < 4; k++) {
            vertices[k] = voxel_face_vertices_n[d][k];
            vertices[k].y = vertices[k].y > 0 ? top : below;
        }
        zox_build_voxel_face(data.mesh_data, voxel_face_indicies_n + d * voxel_face_indicies_length, vertices,
            data.whole_texture ? voxel_face_uvs[d] : &uvs[d * 4],
            positionf, float3_single(voxel_scale));
    }
}

// the faces a filled grid shows, into data's mesh; scale is the chunk's size, as build_textured.c's chunk_scale
//  - not inlined: in a system as long as its, gcc left each face a call (its disassembly, 2026-12-30)
__attribute__((noinline)) void build_textured_grid(const voxel_grid* grid, terrain_build_data data, byte depth, float scale) {
    const int size = octree_size(depth);
    const int length = grid->length;
    const float voxel_scale = scale / size;
    for (int x = 0; x < size; x++) for (int y = 0; y < size; y++) {
        int i = voxel_grid_index(length, x, y, 0);
        for (int z = 0; z < size; z++, i++) {
            const byte shows = voxel_grid_shows(grid, size, i, x, y, z);
            if (!shows) {
                continue;
            }
            const entity voxel = grid->kinds.value[grid->voxels[i]];
            const float2* uvs = data.whole_texture ? NULL :
                data.tilemap_uvs->value + tilemap_uvs_at(data.tiles ? entity_table_get(data.tiles, voxel) : 0);
            const float3 positionf = (float3) { x * voxel_scale, y * voxel_scale, z * voxel_scale };
            const byte eighths = voxel_grid_eighths(data, voxel);
            const byte lowered = eighths && ((shows >> direction_up) & 1);
            float3 lowered_vertices[4];
            for (byte d = 0; d < 6; d++) {
                if (!((shows >> d) & 1)) {
                    continue;
                }
                const float3* vertices = voxel_face_vertices_n[d];
                if (lowered) {
                    for (byte k = 0; k < 4; k++) {
                        lowered_vertices[k] = vertices[k];
                        if (lowered_vertices[k].y > 0) {
                            lowered_vertices[k].y = eighths / (float) zox_water_level_source;
                        }
                    }
                    vertices = lowered_vertices;
                }
                const float2* uv = data.whole_texture ? voxel_face_uvs[d] : &uvs[d * 4];
                const int* indices = voxel_face_indicies_n + d * voxel_face_indicies_length;
                int k;
                const byte* tile = voxel_border_tile(&grid->borders, d, size, x, y, z, &k);
                if (!tile) {
                    zox_build_voxel_face(data.mesh_data, indices, vertices, uv, positionf, float3_single(voxel_scale));
                    continue;
                }
                for (int t = 0; t < k * k; t++) {
                    if (tile[t] != 2) continue;
                    float3 clipped[4];
                    float2 clipped_uv[4];
                    for (byte c = 0; c < 4; c++) {
                        const float2 at = voxel_subface_corner(t, k, c);
                        clipped[c] = float3_add(vertices[0], float3_add(
                            float3_scale(float3_sub(vertices[3], vertices[0]), at.x),
                            float3_scale(float3_sub(vertices[1], vertices[0]), at.y)));
                        clipped_uv[c] = float2_add(uv[0], float2_add(
                            float2_multiply_float(float2_sub(uv[3], uv[0]), at.x),
                            float2_multiply_float(float2_sub(uv[1], uv[0]), at.y)));
                    }
                    zox_build_voxel_face(data.mesh_data, indices, clipped, clipped_uv, positionf, float3_single(voxel_scale));
                }
            }
            if (data.levels) {
                build_textured_grid_steps(grid, data, i, uvs, shows, positionf, voxel_scale);
            }
        }
    }
}
