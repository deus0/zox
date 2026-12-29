// tst: gpu_mesh_frame_full, more models meshed in a frame than it has room for: the rest wait, none is left without its mesh
//  - a model of one voxel with 4000 lod meshes, their grids filled, all to mesh in one frame (zox_vox_gpu_rush, as after
//      a gpu restore)
//  - each has its 6 faces some frames later
//  - a refused dispatch left its count at 0, read as a model with nothing to draw (a window back from being minimised
//      as its world loaded, 2026-12-30)
//  - run: bash bsh/tst.sh gpu_mesh_frame_full --vulkan --unity
#define zox_tst_gff_count 4000
static entity zox_tst_gff_model = 0;
static entity zox_tst_gff_meshes[zox_tst_gff_count];
static int zox_tst_gff_frames = 0;
static int zox_tst_gff_first = 0;       // sent the first frame any were

static void zox_tst_gff_spawn(ecs* world) {
    const entity model = zox_tst_gff_model = zox_new();
    VoxelNode tree;
    create_VoxelNode(&tree);
    set_VoxelNode(&tree, 1, (byte3) { 0, 0, 0 }, 1);
    zox_set_ptr(model, VoxelNode, tree);
    color_rgb palette[1] = { { 200, 100, 50 } };
    const ColorRGBs colors = { .value = palette, .length = 1 };
    zox_set_ptr(model, ColorRGBs, colors);
    zox_setv(model, NodeDepth, 1);
    zox_setv(model, ChunkSize, int3_single(2));
    zox_setv(model, BlockScale, 1);
    initialize_voxel_lock(world, model);
    vox_gpu_source source;
    vox_gpu_source_set(world, &source, model, model, zox_block_material_solid, 1);
    for (int i = 0; i < zox_tst_gff_count; i++) {
        const entity e = zox_tst_gff_meshes[i] = zox_new();
        zox_set_parent(world, e, model);
        zox_add(e, VoxLodMesh);
        zox_add(e, GpuMesh);
        zox_setv(e, RenderDepth, 1);
        zox_setv(e, MeshGPULink, spawn_gpu_mesh_buffers());
        zox_setv(e, ColorsGPULink, zox_gpu_create_buffer());
        zox_setv(e, MeshCommandGPULink, guint2_zero);
        zox_setv(e, MeshFaceRoom, 0);
        zox_setv(e, MeshFence, 0);
        zox_setv(e, MeshRenderCount, 0);
        GridVoxels grid = { 0 };
        MeshVertices corners = { 0 };
        uint faces = 0;
        vox_gpu_fill_grid(world, &source, 2, &grid, &faces, &corners, 1);
        zox_set_data(e, GridVoxels, grid);
        zox_set_data(e, MeshVertices, corners);
        zox_setv(e, GridFaces, faces);
        zox_add(e, GridFilled);
    }
    zox_vox_gpu_rush = 1;
}

byte zox_tst_gpu_frame_full_ready(ecs* world) {
    zox_tst_waiting = "every model's mesh sent and its count back";
    if (!zox_gpu_compute_supported()) {
        return 0;
    }
    if (!zox_tst_gff_model) {
        zox_tst_gff_spawn(world);
        return 0;
    }
    int waiting = 0, pending = 0;
    for (int i = 0; i < zox_tst_gff_count; i++) {
        waiting += zox_has(zox_tst_gff_meshes[i], GridFilled);
        pending += zox_getv(zox_tst_gff_meshes[i], MeshFence) != 0;
    }
    if (waiting < zox_tst_gff_count) {
        zox_tst_gff_first = zox_tst_gff_first ? zox_tst_gff_first : zox_tst_gff_count - waiting;
        zox_tst_gff_frames += waiting > 0;
    }
    return !waiting && !pending;
}

void zox_tst_gpu_frame_full_check(ecs* world) {
    int bare = 0;
    for (int i = 0; i < zox_tst_gff_count; i++) {
        bare += zox_getv(zox_tst_gff_meshes[i], MeshRenderCount) != 6 * 6;
    }
    zox_log("[%i] sent the first frame, [%i] frames more", zox_tst_gff_first, zox_tst_gff_frames);
    zox_tst_check(!bare, "[%i] of [%i] models have no mesh", bare, zox_tst_gff_count);
    zox_delete(zox_tst_gff_model);
}
