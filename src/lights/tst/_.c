#include "sides.c"
#include "chunk3_parent.c"
#include "water_light.c"
#include "light_pass.c"
#include "chunk_uvs.c"
#include "block_sides.c"
#include "edit_neighbours.c"
#include "glow.c"
#include "gpu.c"
#include "gpu_neighbours.c"
#include "dark_last_step.c"
#include "light_step.c"
#include "chunk_cull.c"
#include "seal.c"
#include "settings_live.c"
#include "perf.c"
#include "perf_gpu.c"
// tst: smooth_lights, a face's vertices are lit by the air around them (lights3/sys/build_smooth.c)
//  - a vertex is the face's light, its two edges' and its corner's averaged (smooth_vertex_light)
//  - a corner behind two solid edges doesn't leak its light round them, it counts as darklight
//  - on real octrees: a floor voxel's up face, two solid blocks on its edges, bright air in the corner between
//  - past the chunks: the sky (sunlight) above, dark elsewhere
//  - a wall's face into a shut door: flat, the darkest open air round it (the room's), not the sunlit outside's
//  - run: bash bsh/tst.sh smooth_lights
// every face of every voxel at depth: the grid's vertex lights against the trees' (smooth_face_lights), mismatches
static int zox_tst_smooth_grid_mismatches(const LightOctree** lights, spinlock** lights_locks, const chunk_voxels* voxels,
    spinlock** voxels_locks, entity_table* solidity, byte depth)
{
    smooth_grid grid = { 0 };
    if (!smooth_grid_fill(&grid, lights, lights_locks, voxels, voxels_locks, depth)) {
        return -1;
    }
    int mismatches = 0;
    const byte length = octree_size(depth);
    for (byte x = 0; x < length; x++) for (byte y = 0; y < length; y++) for (byte z = 0; z < length; z++)
    for (byte direction = 0; direction < 6; direction++) {
        byte from_trees[4], from_grid[4];
        smooth_face_lights(lights, lights_locks, voxels, voxels_locks, solidity, (byte3) { x, y, z }, depth, direction, from_trees);
        smooth_face_lights_grid(&grid, grid.lights, solidity, (byte3) { x, y, z }, direction, from_grid);
        mismatches += memcmp(from_trees, from_grid, 4) != 0;
    }
    smooth_grid_free(&grid);
    return mismatches;
}

byte zox_tst_smooth_lights_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_smooth_lights_check(ecs* world) {
    (void) world;
    // the rule
    zox_tst_check(smooth_vertex_light(100, 100, 100, 100, 0, 0) == 100, "open air isn't its light");
    zox_tst_check(smooth_vertex_light(100, 16, 100, 200, 1, 0) == (100 + 16 + 100 + 200) / 4, "one solid edge hid the corner");
    zox_tst_check(smooth_vertex_light(100, 16, 16, 255, 1, 1) == (100 + 16 + 16 + darklight) / 4, "two solid edges leaked the corner");
    // on octrees: the center chunk only, voxel 1 is solid
    const byte depth = 2;
    VoxelNode voxel_trees[27];
    LightOctree light_trees[27];
    chunk_voxels voxels[27];
    const LightOctree* lights[27];
    spinlock lock_values[54];
    spinlock* voxels_locks[27];
    spinlock* lights_locks[27];
    const byte center = OCTREE_INDEX(0, 0, 0);
    for (byte i = 0; i < 27; i++) {
        voxels[i] = (chunk_voxels) { NULL };
        lights[i] = NULL;
        spinlock_init(&lock_values[i]);
        spinlock_init(&lock_values[27 + i]);
        voxels_locks[i] = &lock_values[i];
        lights_locks[i] = &lock_values[27 + i];
    }
    voxel_trees[center] = octree_leaf(0);
    light_trees[center] = octree_leaf(darklight);
    voxels[center].tree = &voxel_trees[center];
    lights[center] = &light_trees[center];
    zox_tst_entity_table(solidity, 0, 1, 0);
    VoxelNode* v = &voxel_trees[center];
    LightOctree* l = &light_trees[center];
    // the floor voxel at 1,1,1, its face looks up into 1,2,1
    set_VoxelNode(v, depth, (byte3) { 1, 1, 1 }, 1);
    // solid on the face's -x and -z edges, the corner between them (0,2,0) air and bright
    set_VoxelNode(v, depth, (byte3) { 0, 2, 1 }, 1);
    set_VoxelNode(v, depth, (byte3) { 1, 2, 0 }, 1);
    const byte3 lit[] = { { 1, 2, 1 }, { 2, 2, 1 }, { 1, 2, 2 }, { 2, 2, 2 }, { 2, 2, 0 }, { 0, 2, 2 } };
    for (byte i = 0; i < sizeof(lit) / sizeof(lit[0]); i++) {
        set_LightOctree(l, depth, lit[i], 100);
    }
    set_LightOctree(l, depth, (byte3) { 0, 2, 0 }, 255);
    byte vertex_lights[4];
    smooth_face_lights(lights, lights_locks, voxels, voxels_locks, &solidity, (byte3) { 1, 1, 1 }, depth, direction_up, vertex_lights);
    zox_log("[tst] smooth up face vertices [%i] [%i] [%i] [%i]", vertex_lights[0], vertex_lights[1], vertex_lights[2], vertex_lights[3]);
    // --: both edges solid, the bright corner is hidden (it leaked: (100 + 16 + 16 + 255) / 4 = 96)
    zox_tst_check(vertex_lights[0] == (100 + darklight + darklight + darklight) / 4,
        "the corner behind two solids leaked, vertex [%i]", vertex_lights[0]);
    // -+ and +-: one solid edge, the corner is seen
    zox_tst_check(vertex_lights[1] == (100 + darklight + 100 + 100) / 4, "vertex -+ is [%i]", vertex_lights[1]);
    zox_tst_check(vertex_lights[3] == (100 + 100 + darklight + 100) / 4, "vertex +- is [%i]", vertex_lights[3]);
    // ++: open air all round
    zox_tst_check(vertex_lights[2] == 100, "vertex ++ is [%i]", vertex_lights[2]);
    // the chunk's top: the sky above, past it
    set_VoxelNode(v, depth, (byte3) { 3, 3, 3 }, 1);
    smooth_face_lights(lights, lights_locks, voxels, voxels_locks, &solidity, (byte3) { 3, 3, 3 }, depth, direction_up, vertex_lights);
    zox_tst_check(vertex_lights[0] == sunlight && vertex_lights[2] == sunlight, "the sky over the chunk's top isn't sunlight [%i]", vertex_lights[0]);
    // a wall's face into a shut door (voxel 2, light_solidity_open), its filler over it, the floor under: the outside
    //  (-x) sunlit, the room (+x) dark; flat, the room's light (its -x vertices averaged the outside in, lit by a door)
    solidity.values[2] = light_solidity_open;
    set_VoxelNode(v, depth, (byte3) { 2, 1, 2 }, 1);
    set_VoxelNode(v, depth, (byte3) { 2, 1, 3 }, 2);
    set_VoxelNode(v, depth, (byte3) { 2, 2, 3 }, 2);
    for (byte x = 1; x <= 3; x++) {
        set_VoxelNode(v, depth, (byte3) { x, 0, 3 }, 1);
    }
    set_LightOctree(l, depth, (byte3) { 1, 1, 3 }, 200);
    set_LightOctree(l, depth, (byte3) { 1, 2, 3 }, 200);
    smooth_face_lights(lights, lights_locks, voxels, voxels_locks, &solidity, (byte3) { 2, 1, 2 }, depth, direction_front, vertex_lights);
    zox_log("[tst] a wall's face into a shut door [%i] [%i] [%i] [%i]", vertex_lights[0], vertex_lights[1], vertex_lights[2], vertex_lights[3]);
    for (byte i = 0; i < 4; i++) {
        zox_tst_check(vertex_lights[i] == darklight, "a wall's face into a shut door took the outside's light, vertex [%i] [%i]", i,
            vertex_lights[i]);
    }
    // the room lit too: its light
    set_LightOctree(l, depth, (byte3) { 3, 1, 3 }, 120);
    set_LightOctree(l, depth, (byte3) { 3, 2, 3 }, 120);
    smooth_face_lights(lights, lights_locks, voxels, voxels_locks, &solidity, (byte3) { 2, 1, 2 }, depth, direction_front, vertex_lights);
    zox_tst_check(vertex_lights[0] == 120 && vertex_lights[2] == 120, "a wall's face into a door, both sides lit, is [%i] not [120]",
        vertex_lights[0]);
    // the flattened grid the meshes light from gives the same lights, every face
    const int mismatches = zox_tst_smooth_grid_mismatches(lights, lights_locks, voxels, voxels_locks, &solidity, depth);
    zox_tst_check(!mismatches, "[%i] faces light differently from the grid than from the trees", mismatches);
    collapse_VoxelNode(v);
    collapse_LightOctree(l);
}

// tst: lod_lights, a coarse lod mesh reads lights from a detailed light tree (dark faces in the distance)
//  - an open light node's own value is stale (set when it split); a coarse read uses air touching its voxel surfaces
//  - in a chunk, and across into a neighbor chunk, and smooth lighting at a coarse depth isn't dark
//  - run: bash bsh/tst.sh lod_lights
void zox_tst_lod_lights_check(ecs* world) {
    // A corner light sample follows three orthogonal links, even when this is its only loaded path.
    entity path[4];
    for (int i = 0; i < 4; i++) {
        path[i] = zox_new();
        zox_set(path[i], ChunkNeighbors, { 0 });
    }
    const byte directions[] = { direction_right, direction_up, direction_front };
    sbyte3 offset = sbyte3_zero;
    for (int i = 0; i < 3; i++) {
        zox_getm(path[i], ChunkNeighbors)->value[directions[i]] = path[i + 1];
        offset = sbyte3_add(offset, neighbor_offsets[directions[i]]);
    }
    entity nearby[27];
    fetch_nearby_chunks(world, path[0], zox_getv(path[0], ChunkNeighbors), nearby);
    zox_tst_check(nearby[OCTREE_INDEX3(offset)] == path[3], "the diagonal chunk's light is missing from the grid");
    for (int i = 0; i < 4; i++) {
        zox_delete(path[i]);
    }
    // A shaded neighbour unloads and later returns with a different light.
    byte levels[27] = { 0 };
    ushort blocks[27] = { 0 };
    entity seen[2] = { 0, 300 }, later[2] = { 0, 7 };
    smooth_grid edge = { .length = 3, .lights = levels, .voxels = blocks, .kinds = { .value = seen, .length = 2 } };
    GridBorderSamples border = { 0 };
    const byte left = OCTREE_INDEX(-1, 0, 0);
    edge.present[left] = edge.voxels_present[left] = 1;
    levels[4] = 75;
    blocks[4] = 1;
    smooth_grid_keep_border(&edge, &border, 0);
    edge.present[left] = edge.voxels_present[left] = 0;
    levels[4] = blocks[4] = 0;
    edge.kinds = (ChunkBlocks) { 0 };       // another grid, its list another
    add_to_ChunkBlocks(&edge.kinds, later[0]);
    add_to_ChunkBlocks(&edge.kinds, later[1]);
    smooth_grid_keep_border(&edge, &border, 1u << left);
    zox_tst_check(edge.present[left] && levels[4] == 75 && edge.kinds.value[blocks[4]] == 300 && !edge.voxels_present[left],
        "unloaded border changed its shade or remained present for face culling");
    edge.voxels_present[left] = 1;
    levels[4] = 190;
    smooth_grid_keep_border(&edge, &border, 1u << left);
    edge.present[left] = edge.voxels_present[left] = 0;
    levels[4] = 0;
    smooth_grid_keep_border(&edge, &border, 1u << left);
    zox_tst_check(levels[4] == 190, "the returning neighbour did not refresh its border light");
    resize_GridBorderSamples(&border, 0);
    dispose_ChunkBlocks(&edge.kinds);
    const byte detail = 2, coarse = 1;
    VoxelNode voxel_trees[27];
    LightOctree light_trees[27];
    chunk_voxels voxels[27];
    const LightOctree* lights[27];
    spinlock lock_values[54];
    spinlock* voxels_locks[27];
    spinlock* lights_locks[27];
    for (byte i = 0; i < 27; i++) {
        voxels[i] = (chunk_voxels) { NULL };
        lights[i] = NULL;
        spinlock_init(&lock_values[i]);
        spinlock_init(&lock_values[27 + i]);
        voxels_locks[i] = &lock_values[i];
        lights_locks[i] = &lock_values[27 + i];
    }
    const byte center = OCTREE_INDEX(0, 0, 0), right = OCTREE_INDEX(1, 0, 0);
    const byte chunks[2] = { center, right };
    for (byte c = 0; c < 2; c++) {
        voxel_trees[chunks[c]] = octree_leaf(0);
        light_trees[chunks[c]] = octree_leaf(darklight);
        voxels[chunks[c]].tree = &voxel_trees[chunks[c]];
        lights[chunks[c]] = &light_trees[chunks[c]];
    }
    zox_tst_entity_table(solidity, 0, 1, 0);
    // a coarse solid voxel (0,0,0) at depth 1, the air above it lit only in its detailed leaves
    set_VoxelNode(&voxel_trees[center], coarse, byte3_zero, 1);
    for (byte x = 0; x < 2; x++) for (byte y = 2; y < 4; y++) for (byte z = 0; z < 2; z++) {
        set_LightOctree(&light_trees[center], detail, (byte3) { x, y, z }, 200);
    }
    // its neighbor across +x: lit leaves beside the coarse voxel (1,0,0) at depth 1
    set_VoxelNode(&voxel_trees[center], coarse, (byte3) { 1, 0, 0 }, 1);
    for (byte y = 0; y < 2; y++) for (byte z = 0; z < 2; z++) {
        set_LightOctree(&light_trees[right], detail, (byte3) { 0, y, z }, 150);
    }
    const byte stale = octree_value(light_trees[center]);      // an open node of its own has the value it opened with
    const byte up = getv_nearby_max_LightOctree(lights, lights_locks, byte3_zero, coarse, (sbyte3) { 0, 1, 0 }, darklight);
    const byte across = getv_nearby_max_LightOctree(lights, lights_locks, (byte3) { 1, 0, 0 }, coarse, (sbyte3) { 1, 0, 0 }, darklight);
    zox_log("[tst] coarse read: stale [%i] leaf max [%i], across chunks [%i]", stale, up, across);
    zox_tst_check(stale != 200, "the open node held its leaves' light, the test can't see the stale read");
    zox_tst_check(up == 200, "a coarse read above lit leaves gave [%i]", up);
    zox_tst_check(across == 150, "a coarse read into the neighbor chunk's lit leaves gave [%i]", across);
    // smooth lighting at the coarse depth: the up face isn't dark
    byte vertex_lights[4];
    smooth_face_lights(lights, lights_locks, voxels, voxels_locks, &solidity, byte3_zero, coarse, direction_up, vertex_lights);
    zox_log("[tst] coarse up face vertices [%i] [%i] [%i] [%i]", vertex_lights[0], vertex_lights[1], vertex_lights[2], vertex_lights[3]);
    for (byte v = 0; v < 4; v++) {
        zox_tst_check(vertex_lights[v] > darklight * 2, "coarse vertex [%i] is dark [%i]", v, vertex_lights[v]);
    }
    // the grid at the coarse depth and at the detailed one, across the two chunks
    const int coarse_mismatches = zox_tst_smooth_grid_mismatches(lights, lights_locks, voxels, voxels_locks, &solidity, coarse);
    const int detail_mismatches = zox_tst_smooth_grid_mismatches(lights, lights_locks, voxels, voxels_locks, &solidity, detail);
    zox_tst_check(!coarse_mismatches && !detail_mismatches, "the grid lights [%i] coarse and [%i] detailed faces differently from the trees",
        coarse_mismatches, detail_mismatches);
    // Only the air touching a face belongs in its coarse sample, not brighter air farther inside the coarse cell.
    for (byte x = 0; x < 2; x++) for (byte z = 0; z < 2; z++) {
        set_LightOctree(&light_trees[center], detail, (byte3) { x, 2, z }, 80);
        set_LightOctree(&light_trees[center], detail, (byte3) { x, 3, z }, 240);
        set_LightOctree(&light_trees[right], detail, (byte3) { 0, x, z }, 90);
        set_LightOctree(&light_trees[right], detail, (byte3) { 1, x, z }, 220);
    }
    const byte whole_up = getv_nearby_max_LightOctree(lights, lights_locks, byte3_zero, coarse,
        (sbyte3) { 0, 1, 0 }, darklight);
    const byte whole_across = getv_nearby_max_LightOctree(lights, lights_locks, (byte3) { 1, 0, 0 }, coarse,
        (sbyte3) { 1, 0, 0 }, darklight);
    const byte touching_up = getv_nearby_surface_LightOctree(lights, lights_locks, voxels, voxels_locks, byte3_zero,
        coarse, (sbyte3) { 0, 1, 0 }, darklight);
    const byte touching_across = getv_nearby_surface_LightOctree(lights, lights_locks, voxels, voxels_locks,
        (byte3) { 1, 0, 0 }, coarse, (sbyte3) { 1, 0, 0 }, darklight);
    zox_log("[tst] coarse surface light: whole-cell [%i/%i], touching air [%i/%i]", whole_up, whole_across,
        touching_up, touching_across);
    const entity touching_solid = chunk_voxel(voxels[center], detail, (byte3) { 3, 0, 0 });
    zox_tst_check(touching_solid == 1, "the cross-chunk fixture's touching solid is [%i], expected 1", touching_solid);
    zox_tst_check(whole_up == 240 && whole_across == 220, "the whole-cell antithesis changed [%i/%i]", whole_up,
        whole_across);
    zox_tst_check(touching_up == 80, "the coarse floor took brighter air above its touching layer [%i]", touching_up);
    zox_tst_check(touching_across == 90, "the coarse side took brighter air beyond its touching layer [%i]", touching_across);
    const int surface_mismatches = zox_tst_smooth_grid_mismatches(lights, lights_locks, voxels, voxels_locks, &solidity,
        coarse);
    zox_tst_check(!surface_mismatches, "[%i] coarse surface faces light differently from the grid than from the trees",
        surface_mismatches);
    // A settled neighbour drawing its root can retain finer voxels. The GPU border must sample the drawn root.
    set_VoxelNode(&voxel_trees[right], detail, byte3_zero, 1);
    octree_set_value(&voxel_trees[right], 2);
    smooth_grid grid = { .use_neighbor_depths = 1 };
    if (smooth_grid_fill(&grid, lights, lights_locks, voxels, voxels_locks, detail)) {
        const entity across_root = smooth_grid_voxel(&grid, (byte3) { 3, 0, 0 }, (sbyte3) { 1, 0, 0 });
        zox_tst_check(across_root == 2, "depth-zero border read voxel [%i], expected the root [2]", across_root);
        smooth_grid_free(&grid);
    } else {
        zox_tst_check(0, "could not build the depth-zero border grid");
    }
    for (byte c = 0; c < 2; c++) {
        collapse_VoxelNode(&voxel_trees[chunks[c]]);
        collapse_LightOctree(&light_trees[chunks[c]]);
    }
}

static inline uint zox_tst_gpu_lod_mesh(const smooth_grid* grid, byte depth, uint* internal, float2* start, float2* span) {
    GpuMesher mesher;
    *internal = 0;
    *start = *span = float2_zero;
    zox_tst_check(gpu_mesher_create(&mesher, octree_size(depth) * octree_size(depth) * octree_size(depth) * 3),
        "could not create the lod border mesher");
    if (!mesher.program) {
        return 0;
    }
    mesher.edge_faces = 0;
    uint present = 0;
    for (byte i = 0; i < 27; i++) {
        present |= (uint) grid->voxels_present[i] << i;
    }
    const uint cells = gpu_mesh_grid_bytes(depth);
    uint stones[grid->kinds.length];
    for (int i = 0; i < grid->kinds.length; i++) {
        stones[i] = i ? gpu_mesh_block(zox_block_material_solid, 0, 0, 1, 0) : 0;
    }
    gpu_mesher_set_blocks(&mesher, 0, zox_block_material_solid, 0);
    GridVoxels packed = { 0 };
    voxel_grid_pack(&packed, grid->voxels, stones, grid->kinds.length, cells, &grid->borders);
    gpu_mesh_grid(&mesher, packed.value, NULL, depth, present, 0, NULL);
    resize_GridVoxels(&packed, 0);
    const uint faces = gpu_mesher_read_faces(&mesher);
    float4* vertices = malloc(sizeof(float4) * 4 * (faces ? faces : 1));
    if (vertices && faces) {
        zox_gpu_storage_read(mesher.vertices, 0, sizeof(float4) * 4 * faces, vertices);
    }
    for (uint i = 0; vertices && i < 4 * faces; i += 4) {
        if (gpu_mesh_vertex_direction((int) vertices[i].w) != direction_right) {
            continue;
        }
        (*internal)++;
        float2 low = { vertices[i].y, vertices[i].z }, high = low;
        *start = low;
        for (byte k = 1; k < 4; k++) {
            low.x = fminf(low.x, vertices[i + k].y);
            low.y = fminf(low.y, vertices[i + k].z);
            high.x = fmaxf(high.x, vertices[i + k].y);
            high.y = fmaxf(high.y, vertices[i + k].z);
        }
        span->x = fmaxf(span->x, high.x - low.x);
        span->y = fmaxf(span->y, high.y - low.y);
    }
    gpu_mesher_dispose(&mesher);
    free(vertices);
    return faces;
}

// tst: gpu_compute_minimal, one invocation writes four known vec4s to a storage buffer
void zox_tst_gpu_compute_minimal_check(ecs* world) {
    (void) world;
    GpuMesher mesher;
    zox_tst_check(gpu_mesher_create(&mesher, 1), "could not create the minimal compute fixture");
    if (!mesher.program) {
        return;
    }
    const char* source =
        "layout(local_size_x = 4) in;\n"
        "layout(std430, binding = 0) writeonly buffer Output { vec4 values[]; };\n"
        "layout(std430, binding = 1) buffer Command { uint count; };\n"
        "layout(std430, binding = 2) writeonly buffer Lights { uint lights[]; };\n"
        "const vec3 corners[4] = vec3[4](vec3(0, 1, 0), vec3(0, 1, 1), vec3(1, 1, 1), vec3(1, 1, 0));\n"
        "void main() {\n"
        "    atomicAdd(count, 6u);\n"
        "    for (int i = 0; i < 4; i++) { values[i] = vec4(vec3(0) + corners[i], 1); lights[i] = uint(i); }\n"
        "}\n";
    const uint program = zox_gpu_compute_program(source);
    zox_tst_check(program, "could not compile the minimal compute probe");
    if (program) {
        zox_gpu_compute_use(program);
        zox_gpu_storage_bind(0, mesher.vertices);
        zox_gpu_storage_bind(1, mesher.command);
        zox_gpu_storage_bind(2, mesher.vertex_lights);
        zox_gpu_compute_dispatch(1, 1, 1);
        zox_gpu_compute_use(0);
        float4 values[4];
        if (zox_gpu_storage_read(mesher.vertices, 0, sizeof(values), values)) {
            const float3 expected[4] = { { 0, 1, 0 }, { 0, 1, 1 }, { 1, 1, 1 }, { 1, 1, 0 } };
            for (byte i = 0; i < 4; i++) {
                zox_tst_check(values[i].x == expected[i].x && values[i].y == expected[i].y && values[i].z == expected[i].z &&
                    values[i].w == 1, "compute corner [%i] is [%f %f %f %f]", i,
                    values[i].x, values[i].y, values[i].z, values[i].w);
            }
        }
        zox_gpu_dispose_program(program);
    }
    gpu_mesher_dispose(&mesher);
}

// tst: gpu_mesh_minimal, one voxel makes one upward face with exact corners, no neighbours, lights or lods
void zox_tst_gpu_mesh_minimal_check(ecs* world) {
    (void) world;
    GpuMesher mesher;
    if (!gpu_mesher_create(&mesher, 1)) {
        zox_tst_check(0, "could not create the minimal gpu mesher");
        return;
    }
    mesher.edge_faces = 0;
    byte packed[28] = { 0 };
    packed[13] = 1;
    gpu_mesh_grid(&mesher, packed, NULL, 0, 0, 0, NULL);
    const uint faces = gpu_mesher_read_faces(&mesher);
    zox_tst_check(faces == 1, "one voxel made [%u] faces, expected one upward face", faces);
    float4 vertices[4];
    if (faces == 1 && zox_gpu_storage_read(mesher.vertices, 0, sizeof(vertices), vertices)) {
        const float3 expected[4] = { { 0, 1, 0 }, { 0, 1, 1 }, { 1, 1, 1 }, { 1, 1, 0 } };
        for (byte i = 0; i < 4; i++) {
            const float3 actual = { vertices[i].x, vertices[i].y, vertices[i].z };
            zox_tst_check(float3_equals(actual, expected[i]),
                "minimal corner [%i] is [%f %f %f], expected [%f %f %f]", i,
                actual.x, actual.y, actual.z, expected[i].x, expected[i].y, expected[i].z);
        }
        zox_tst_check(gpu_mesh_vertex_direction((int) vertices[0].w) == direction_up,
            "the minimal face isn't upward");
    }
    gpu_mesher_dispose(&mesher);
}

// tst: gpu_liquid_minimal, one liquid voxel at full and half height keeps its corners and whole-texture uvs
void zox_tst_gpu_liquid_minimal_check(ecs* world) {
    (void) world;
    GpuMesher mesher;
    if (!gpu_mesher_create(&mesher, 1)) {
        zox_tst_check(0, "could not create the minimal liquid mesher");
        return;
    }

    mesher.edge_faces = 0;
    for (byte mode = 0; mode < 3; mode++) {
        const uint kinds[2] = { 0, gpu_mesh_block(zox_block_material_liquid, 0, mode ? 4 : 0, 0, 0) };
        gpu_mesher_set_blocks(&mesher, 0, zox_block_material_liquid, 1);
        gpu_mesher_set_whole_texture(&mesher);
        ushort voxels[28] = { 0 };
        byte light_grid[54] = { 0 };
        voxels[13] = 1;
        GridVoxels packed = { 0 };
        voxel_grid_pack(&packed, voxels, kinds, 2, 28, &(voxel_borders) { 0 });
        memset(light_grid, 255, 27);
        mesher.blocks = mode == 2;
        mesher.light_stride = mode == 2 ? 2 : 1;
        GpuMeshLighting lighting = { .darklight = darklight, .sunlight = sunlight };
        gpu_mesh_grid(&mesher, packed.value, mode == 2 ? light_grid : NULL, 0, 1u << 13, 1u << 13, &lighting);
        resize_GridVoxels(&packed, 0);
        const uint faces = gpu_mesher_read_faces(&mesher);
        zox_tst_check(faces == 1, "liquid mode [%i] made [%u] faces, expected its top", mode, faces);
        float4 vertices[4];
        if (faces == 1 && zox_gpu_storage_read(mesher.vertices, 0, sizeof(vertices), vertices)) {
            const float top = mode ? 0.5f : 1.0f;
            const float3 expected[4] = { { 0, top, 0 }, { 0, top, 1 }, { 1, top, 1 }, { 1, top, 0 } };
            for (byte i = 0; i < 4; i++) {
                const float3 actual = { vertices[i].x, vertices[i].y, vertices[i].z };
                zox_tst_check(float3_equals(actual, expected[i]),
                    "liquid mode [%i] corner [%i] is [%f %f %f], expected [%f %f %f]", mode, i,
                    actual.x, actual.y, actual.z, expected[i].x, expected[i].y, expected[i].z);
            }
        }
        float2 uvs[4];
        if (faces == 1 && zox_gpu_storage_read(mesher.vertex_uvs, 0, sizeof(uvs), uvs)) {
            float2 low = uvs[0], high = uvs[0];
            for (byte i = 1; i < 4; i++) {
                low.x = fminf(low.x, uvs[i].x);
                low.y = fminf(low.y, uvs[i].y);
                high.x = fmaxf(high.x, uvs[i].x);
                high.y = fmaxf(high.y, uvs[i].y);
            }
            zox_tst_check(fabsf(high.x - low.x - 1) < 0.01f && fabsf(high.y - low.y - 1) < 0.01f,
                "liquid mode [%i] uvs do not span the whole texture", mode);
        }
    }
    gpu_mesher_dispose(&mesher);
}

// tst: gpu_lod_borders, the grid the gpu meshes reads a finer neighbour's leaves, not an open coarse node's stale air
//  - a coarse solid chunk beside a finer one, all fine voxels touching it solid but their coarse nodes left valued air
//  - every border cell must hide; the old early-out left them air, exposing the whole internal chunk face
//  - one fine air voxel in a reduced tree exposes a quarter of the coarse face
//  - run: bash bsh/tst.sh gpu_lod_borders
void zox_tst_gpu_lod_borders_check(ecs* world) {
    (void) world;
    const byte coarse = 1, detail = 3;
    const int size = octree_size(coarse), fine_size = octree_size(detail);
    VoxelNode middle = { 0 }, right = { 0 };
    for (int y = 0; y < size; y++) for (int z = 0; z < size; z++) {
        set_VoxelNode(&middle, coarse, (byte3) { size - 1, y, z }, 1);
    }
    // each coarse node by the border: air, open, its 16 fine voxels by the border solid
    VoxelNode kids[octree_length], eights[octree_length], fine[octree_length];
    for (byte i = 0; i < octree_length; i++) {
        for (byte j = 0; j < octree_length; j++) {
            for (byte k = 0; k < octree_length; k++) {
                fine[k] = octree_leaf(!(k & 1));
            }
            eights[j] = j & 1 ? octree_leaf(0) : octree_join(fine, 0);
        }
        kids[i] = i & 1 ? octree_leaf(0) : octree_join(eights, 0);
    }
    right = octree_join(kids, 0);
    VoxelNode trees[27] = { 0 };
    LightOctree light_trees[27] = { 0 };
    chunk_voxels voxels[27] = { { NULL } };
    const LightOctree* lights[27] = { 0 };
    spinlock lock_values[54];
    spinlock* voxel_locks[27] = { 0 };
    spinlock* light_locks[27] = { 0 };
    const byte center = OCTREE_INDEX(0, 0, 0), beside = OCTREE_INDEX(1, 0, 0);
    trees[center] = middle;
    trees[beside] = right;
    memset(&middle, 0, sizeof(middle));
    memset(&right, 0, sizeof(right));
    voxels[center].tree = &trees[center];
    voxels[beside].tree = &trees[beside];
    for (byte i = 0; i < 27; i++) {
        spinlock_init(&lock_values[i]);
        spinlock_init(&lock_values[27 + i]);
        if (voxels[i].tree) {
            voxel_locks[i] = &lock_values[i];
            light_trees[i] = octree_leaf(darklight);
            lights[i] = &light_trees[i];
            light_locks[i] = &lock_values[27 + i];
        }
    }
    smooth_grid grid = { .use_neighbor_depths = 1 };
    grid.voxel_depths[beside] = detail;
    zox_tst_check(smooth_grid_fill(&grid, lights, light_locks, voxels, voxel_locks, coarse), "could not fill the lod grid");
    if (grid.voxels) {
        zox_tst_entity_table(materials, zox_block_material_none, zox_block_material_solid);
        int stale = 0;
        for (int y = 0; y < size; y++) for (int z = 0; z < size; z++) {
            stale += grid.voxels[voxel_grid_index(grid.length, size, y, z)] == 0;
        }
        zox_tst_check(stale == size * size, "the fixture has no air-valued coarse nodes to test");
        smooth_grid_borders(&grid, voxels, voxel_locks, coarse, &materials, zox_block_material_solid);
        int exposed = 0;
        for (int y = 0; y < size; y++) for (int z = 0; z < size; z++) {
            exposed += grid.voxels[voxel_grid_index(grid.length, size, y, z)] == 0;
        }
        zox_tst_check(!exposed, "[%i] solid fine border cells stayed air, exposing internal gpu faces", exposed);
        if (zox_gpu_compute_supported()) {
            uint internal = 0;
            float2 start, span;
            const uint faces = zox_tst_gpu_lod_mesh(&grid, coarse, &internal, &start, &span);
            zox_tst_check(faces == 6, "gpu made [%u] faces, expected 6 outer faces and no internal +x face", faces);
            zox_tst_check(!internal, "gpu emitted [%i] internal +x faces through solid fine neighbours", internal);
        }
        smooth_grid_free(&grid);
    }
    // A real reduced mixed parent retains solid data and children. One air detail exposes a sixteenth of the coarse face.
    set_VoxelNode(&trees[beside], detail, byte3_zero, 0);
    optimize_reduce_VoxelNode(&trees[beside]);
    const VoxelNode mixed = get_VoxelNode(&trees[beside], coarse, byte3_zero);
    zox_tst_check(octree_is_open(mixed) && octree_value(mixed) == 1,
        "the reduced mixed gpu neighbour did not retain solid data and children");
    memset(&grid, 0, sizeof(grid));
    grid.use_neighbor_depths = 1;
    grid.voxel_depths[beside] = detail;
    zox_tst_check(smooth_grid_fill(&grid, lights, light_locks, voxels, voxel_locks, coarse),
        "could not refill the reduced mixed lod grid");
    if (grid.voxels) {
        zox_tst_entity_table(materials, zox_block_material_none, zox_block_material_solid);
        smooth_grid_borders(&grid, voxels, voxel_locks, coarse, &materials, zox_block_material_solid);
        if (zox_gpu_compute_supported()) {
            uint internal = 0;
            float2 start, span;
            const uint faces = zox_tst_gpu_lod_mesh(&grid, coarse, &internal, &start, &span);
            zox_tst_check(faces == 7 && internal == 1,
                "one fine opening needs one +x quad, got [%u] total and [%u] +x", faces, internal);
            zox_tst_check(start.x == 0 && start.y == 0 && span.x == 0.25f && span.y == 0.25f,
                "fine opening needs a quarter-width quad at [0 0], got start [%f %f] size [%f x %f]",
                start.x, start.y, span.x, span.y);
        }
        smooth_grid_free(&grid);
    }
    for (byte i = 0; i < 27; i++) {
        collapse_VoxelNode(&trees[i]);
        collapse_LightOctree(&light_trees[i]);
    }
}

void zox_tst_gpu_lod_depths_check(ecs* world) {
    (void) world;
    const byte pairs[][2] = { { 4, 5 }, { 0, 5 }, { 2, 5 } };
    for (byte test = 0; test < sizeof(pairs) / sizeof(pairs[0]); test++) {
        const byte coarse = pairs[test][0], detail = pairs[test][1];
        const int size = octree_size(coarse), fine_size = octree_size(detail);
        VoxelNode trees[27] = { 0 };
        chunk_voxels voxels[27] = { { NULL } };
        const LightOctree* lights[27] = { 0 };
        spinlock lock_values[27];
        spinlock* locks[27] = { 0 };
        spinlock* light_locks[27] = { 0 };
        const byte center = OCTREE_INDEX(0, 0, 0), beside = OCTREE_INDEX(1, 0, 0);
        for (byte i = 0; i < 27; i++) {
            spinlock_init(&lock_values[i]);
        }
        voxels[center].tree = &trees[center];
        voxels[beside].tree = &trees[beside];
        locks[center] = &lock_values[center];
        locks[beside] = &lock_values[beside];
        for (int y = 0; y < size; y++) for (int z = 0; z < size; z++) {
            set_VoxelNode(&trees[center], coarse, (byte3) { size - 1, y, z }, 1);
        }
        for (int y = 0; y < fine_size; y++) for (int z = 0; z < fine_size; z++) {
            set_VoxelNode(&trees[beside], detail, (byte3) { 0, y, z }, 1);
        }
        set_VoxelNode(&trees[beside], detail, (byte3) { 0, 1, 0 }, 0);
        optimize_reduce_VoxelNode(&trees[center]);
        optimize_reduce_VoxelNode(&trees[beside]);
        smooth_grid grid = { .use_neighbor_depths = 1 };
        grid.voxel_depths[beside] = detail;
        zox_tst_check(smooth_grid_fill(&grid, lights, light_locks, voxels, locks, coarse),
            "could not fill depth pair [%i to %i]", coarse, detail);
        if (grid.voxels && zox_gpu_compute_supported()) {
            zox_tst_entity_table(materials, zox_block_material_none, zox_block_material_solid);
            smooth_grid_borders(&grid, voxels, locks, coarse, &materials, zox_block_material_solid);
            uint internal = 0;
            float2 start, span;
            const uint faces = zox_tst_gpu_lod_mesh(&grid, coarse, &internal, &start, &span);
            // the top and detailed opening, plus the inward left faces; depth 0's left is outside a missing chunk
            const uint expected = (size > 1 ? size * size : 0) + size + 1;
            const float scale = 1.0f / (1 << (detail - coarse));
            zox_tst_check(faces == expected && internal == 1,
                "depth [%i to %i] made [%u] total and [%u] internal faces, expected [%u] and 1",
                coarse, detail, faces, internal, expected);
            zox_tst_check(start.x == scale && start.y == 0 && span.x == scale && span.y == scale,
                "depth [%i to %i] opening start [%f %f] size [%f %f], expected [%f 0] and [%f %f]",
                coarse, detail, start.x, start.y, span.x, span.y, scale, scale, scale);
        }
        smooth_grid_free(&grid);
        for (byte i = 0; i < 27; i++) {
            collapse_VoxelNode(&trees[i]);
        }
    }
}

#include "wide_voxel_faces.c"

entity zox_tst_gpu_plan_mesh;
entity zox_tst_gpu_plan_chunks[27];
byte zox_tst_gpu_plan_stage = 0;

byte zox_tst_gpu_mesh_plan_ready(ecs* world) {
    if (zox_tst_gpu_plan_stage) {
        return 1;
    }
    zox_tst_gpu_plan_stage = 1;
    zox_tst_gpu_plan_mesh = zox_new();
    MeshBorderDepths planned;
    for (byte d = 0; d < 6; d++) {
        planned.value[d] = d;
        const int3 offset = get_direction_int3(d);
        const entity chunk = zox_new();
        zox_setv(chunk, NodeDepth, 5);
        zox_setv(chunk, RenderDepth, 2);
        zox_setv(chunk, ChunkLodDirty, zox_chunk_lod_dirty_toggle);
        zox_tst_gpu_plan_chunks[OCTREE_INDEX(offset.x, offset.y, offset.z)] = chunk;
    }
    zox_set_data(zox_tst_gpu_plan_mesh, MeshBorderDepths, planned);
    return 0;
}

void zox_tst_gpu_mesh_plan_check(ecs* world) {
    smooth_grid grid = { 0 };
    smooth_grid_drawn_depths(world, &grid, zox_tst_gpu_plan_chunks, zox_tst_gpu_plan_mesh);
    for (byte d = 0; d < 6; d++) {
        const int3 offset = get_direction_int3(d);
        const byte at = OCTREE_INDEX(offset.x, offset.y, offset.z);
        zox_tst_check(grid.voxel_depths[at] == d, "planned GPU direction [%i] used depth [%i], expected [%i]",
            d, grid.voxel_depths[at], d);
    }
    smooth_grid_drawn_depths(world, &grid, zox_tst_gpu_plan_chunks, 0);
    for (byte d = 0; d < 6; d++) {
        const int3 offset = get_direction_int3(d);
        const byte at = OCTREE_INDEX(offset.x, offset.y, offset.z);
        zox_tst_check(grid.voxel_depths[at] == chunk_side_open,
            "unplanned GPU direction [%i] used depth [%i], expected open", d, grid.voxel_depths[at]);
        zox_delete(zox_tst_gpu_plan_chunks[at]);
        zox_tst_gpu_plan_chunks[at] = 0;
    }
    zox_delete(zox_tst_gpu_plan_mesh);
    zox_tst_gpu_plan_mesh = 0;
}

void zox_tsts_lights() {
    zox_tst_add("light_seal", zox_tst_light_seal_ready, zox_tst_light_seal_check, 10);
    zox_tst_set_setup("light_seal", NULL, 1);
    zox_tst_add("dark_last_step", zox_tst_dark_last_step_ready, zox_tst_dark_last_step_check, 10);
    zox_tst_add("light_step", zox_tst_maths_ready, zox_tst_light_step_check, 10);
    zox_tst_add("settings_live", zox_tst_settings_live_ready, zox_tst_settings_live_check, 60);
    zox_tst_set_args("settings_live", "--window 128x128");
    zox_tst_set_setup("settings_live", zox_tst_settings_live_setup, 1);
    zox_tst_set_app("settings_live");
    zox_tst_add("water_light", zox_tst_water_light_ready, zox_tst_water_light_check, 60);
    zox_tst_add("light_pass", zox_tst_light_pass_ready, zox_tst_light_pass_check, 60);
    zox_tst_add("chunk_uvs", zox_tst_chunk_uvs_ready, zox_tst_chunk_uvs_check, 60);
    zox_tst_set_args("chunk_uvs", "--window 128x128");
    zox_tst_set_setup("chunk_uvs", zox_tst_chunk_uvs_setup, 1);
    zox_tst_set_app("chunk_uvs");
    zox_tst_add("block_sides", zox_tst_block_sides_ready, zox_tst_block_sides_check, 60);
    zox_tst_add("edit_neighbours", zox_tst_edit_neighbours_ready, zox_tst_edit_neighbours_check, 60);
    zox_tst_add("glow_view", zox_tst_glow_view_ready, zox_tst_glow_view_check, 60);
    zox_tst_set_args("glow_view", "--window 128x128");
    zox_tst_set_setup("glow_view", zox_tst_glow_view_setup, 1);
    zox_tst_set_app("glow_view");
    zox_tst_add("wide_voxel_faces", zox_tst_maths_ready, zox_tst_wide_voxel_faces_check, 10);
    zox_tst_set_setup("wide_voxel_faces", NULL, 1);
    zox_tst_set_manual("wide_voxel_faces");
    zox_tst_add("wide_voxel_gpu", zox_tst_gpu_mesh_lights_ready, zox_tst_wide_voxel_gpu_check, 10);
    zox_tst_set_args("wide_voxel_gpu", "--window 128x128");
    zox_tst_set_setup("wide_voxel_gpu", zox_tst_renderer_setup_or(NULL), 1);
    zox_tst_set_app("wide_voxel_gpu");
    zox_tst_set_manual("wide_voxel_gpu");
    zox_tst_add("lod_lights", zox_tst_smooth_lights_ready, zox_tst_lod_lights_check, 30);
    // the gpu ones wait on a compute context (they passed with no checks headless)
    zox_tst_add("gpu_compute_minimal", zox_tst_gpu_mesh_lights_ready, zox_tst_gpu_compute_minimal_check, 10);
    zox_tst_add("gpu_mesh_minimal", zox_tst_gpu_mesh_lights_ready, zox_tst_gpu_mesh_minimal_check, 10);
    zox_tst_add("gpu_liquid_minimal", zox_tst_gpu_mesh_lights_ready, zox_tst_gpu_liquid_minimal_check, 10);
    zox_tst_add("gpu_lod_borders", zox_tst_gpu_mesh_lights_ready, zox_tst_gpu_lod_borders_check, 10);
    zox_tst_add("gpu_lod_depths", zox_tst_gpu_mesh_lights_ready, zox_tst_gpu_lod_depths_check, 30);
    zox_tst_add("gpu_mesh_plan", zox_tst_gpu_mesh_plan_ready, zox_tst_gpu_mesh_plan_check, 10);
    zox_tst_add("smooth_lights", zox_tst_smooth_lights_ready, zox_tst_smooth_lights_check, 30);
    zox_tst_add("perf_lights", zox_tst_maths_ready, zox_tst_pl_check, 30);
    zox_tst_set_setup("perf_lights", NULL, 1);
    zox_tst_set_perf("perf_lights");
    zox_tst_add("perf_gpu_mesh", zox_tst_pgm_ready, zox_tst_pgm_check, 60);
    zox_tst_set_args("perf_gpu_mesh", "--window 128x128");
    zox_tst_set_setup("perf_gpu_mesh", zox_tst_renderer_setup_or(NULL), 1);
    zox_tst_set_app("perf_gpu_mesh");
    zox_tst_set_perf("perf_gpu_mesh");
    // chunks meshed and drawn, or a compute context, no game: the renderer fixture in lights' own build
    static const char* app_tests[] = { "water_light", "light_pass", "block_sides", "edit_neighbours", "gpu_compute_minimal", "gpu_mesh_minimal",
        "gpu_liquid_minimal", "gpu_lod_borders", "gpu_lod_depths" };
    for (uint i = 0; i < sizeof(app_tests) / sizeof(*app_tests); i++) {
        zox_tst_set_app(app_tests[i]);
        zox_tst_set_setup(app_tests[i], zox_tst_renderer_setup_or(NULL), 1);
    }
}
