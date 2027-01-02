// tst: gpu_smooth, a model the gpu makes smooth is its voxels' faces with their corners settled between each other
//  - a ball has as many faces as in blocks, is closed (every edge there once each way round) and much nearer its true surface
//  - a line a voxel wide keeps its width, each corner within a fifth of a voxel of its own across it; its ends may round
//  - a body's, of two bones: each corner has the bones and weight it has in blocks
//  - run: bash bsh/tst.sh gpu_smooth
#define zox_tst_gsm_depth 5
#define zox_tst_gsm_radius 10.0f

typedef struct {
    int faces;
    float4* corners;
} zox_tst_gsm_mesh;

// its corners, in voxels
static zox_tst_gsm_mesh zox_tst_gsm_make(GpuMesher* mesher, const VoxelNode* model, byte smooth) {
    color_rgb palette[1] = { { 200, 200, 200 } };
    const ColorRGBs colors = { .value = palette, .length = 1 };
    byte ids_value[1] = { zox_block_material_solid };
    const MaterialIDs ids = { .value = ids_value, .length = 1 };
    byte materials[256];
    vox_material_table(&ids, materials);
    byte* grid = calloc(gpu_mesh_grid_bytes(zox_tst_gsm_depth) * 2, 1);
    uint present;
    vox_gpu_fill(grid, model, NULL, materials, zox_block_material_solid, zox_tst_gsm_depth, &present, NULL);
    mesher->smooth = smooth;
    vox_gpu_mesh_grid(mesher, grid, zox_tst_gsm_depth, present, materials, zox_block_material_solid, &colors, NULL);
    free(grid);
    zox_tst_gsm_mesh mesh = { .faces = gpu_mesher_read_faces(mesher) };
    mesh.corners = calloc(mesh.faces * 4 + 1, sizeof(float4));
    zox_gpu_storage_read(mesher->vertices, 0, sizeof(float4) * 4 * mesh.faces, mesh.corners);
    return mesh;
}

// its corners' bones added up (the gpu writes its faces in any order), as a body of two, one over the other
static ulong zox_tst_gsm_bones(GpuMesher* mesher, const VoxelNode* model, byte smooth, int* weighted) {
    color_rgb palette[1] = { { 200, 200, 200 } };
    const ColorRGBs colors = { .value = palette, .length = 1 };
    byte ids_value[1] = { zox_block_material_solid };
    const MaterialIDs ids = { .value = ids_value, .length = 1 };
    byte materials[256];
    vox_material_table(&ids, materials);
    const size_t cells = gpu_mesh_grid_bytes(zox_tst_gsm_depth);
    byte* grid = calloc(cells * 3, 1);
    uint present;
    vox_gpu_fill(grid, model, NULL, materials, zox_block_material_solid, zox_tst_gsm_depth, &present, NULL);
    memset(grid + cells * 2, 255, cells);
    const int size = octree_size(zox_tst_gsm_depth), length = size + 2;
    for (int i = 0; i < length * length * length; i++) {
        if (grid[i]) {
            grid[cells * 2 + i] = (i / length) % length > size / 2;
        }
    }
    mesher->smooth = smooth;
    mesher->skinned = 1;
    mesher->bones_count = 2;
    memset(mesher->parents, 255, sizeof(mesher->parents));
    ((byte*) mesher->parents)[1] = 0;
    vox_gpu_mesh_grid(mesher, grid, zox_tst_gsm_depth, present, materials, zox_block_material_solid, &colors, NULL);
    mesher->skinned = 0;
    free(grid);
    const int corners = gpu_mesher_read_faces(mesher) * 4;
    uint* bones = calloc(corners + 1, sizeof(uint));
    zox_gpu_storage_read(mesher->vertex_lights, 0, sizeof(uint) * corners, bones);
    ulong sum = 0;
    *weighted = 0;
    for (int i = 0; i < corners; i++) {
        sum += (ulong) bones[i] * bones[i] + bones[i];
        *weighted += (bones[i] >> 16) != 0;
    }
    free(bones);
    return sum;
}

static byte zox_tst_gsm_same(float4 a, float4 b) {
    return fabsf(a.x - b.x) + fabsf(a.y - b.y) + fabsf(a.z - b.z) < 0.001f;
}

// how far its corners are off the ball, on average
static float zox_tst_gsm_off(const zox_tst_gsm_mesh* mesh) {
    const float middle = octree_size(zox_tst_gsm_depth) / 2.0f;
    float off = 0;
    for (int i = 0; i < mesh->faces * 4; i++) {
        const float4 v = mesh->corners[i];
        off += fabsf(float3_length((float3) { v.x - middle, v.y - middle, v.z - middle }) - zox_tst_gsm_radius);
    }
    return off / (mesh->faces * 4 + !mesh->faces);
}

static void zox_tst_gpu_smooth_check(ecs* world) {
    (void) world;
    const int length = octree_size(zox_tst_gsm_depth);
    GpuMesher mesher;
    zox_tst_check(gpu_mesher_create(&mesher, 6000), "the gpu mesher couldn't be made");
    if (!mesher.program) {
        return;
    }
    VoxelNode ball, line;
    create_VoxelNode(&ball);
    create_VoxelNode(&line);
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const float3 at = { x + 0.5f - length / 2, y + 0.5f - length / 2, z + 0.5f - length / 2 };
        if (float3_length(at) < zox_tst_gsm_radius) {
            set_VoxelNode(&ball, zox_tst_gsm_depth, (byte3) { x, y, z }, 1);
        }
    }
    for (int y = 8; y < 24; y++) {
        set_VoxelNode(&line, zox_tst_gsm_depth, (byte3) { 12, y, 12 }, 1);
    }
    zox_tst_gsm_mesh blocks = zox_tst_gsm_make(&mesher, &ball, 0), smooth = zox_tst_gsm_make(&mesher, &ball, 1);
    zox_tst_check(smooth.faces > 0 && smooth.faces == blocks.faces, "the ball has [%i] faces smooth, [%i] in blocks", smooth.faces, blocks.faces);
    int open = 0;
    for (int i = 0; i < smooth.faces * 4; i++) {
        const float4 a = smooth.corners[i], b = smooth.corners[(i & ~3) | ((i + 1) & 3)];
        int back = 0;
        for (int j = 0; j < smooth.faces * 4; j++) {
            back += zox_tst_gsm_same(smooth.corners[j], b) && zox_tst_gsm_same(smooth.corners[(j & ~3) | ((j + 1) & 3)], a);
        }
        open += back != 1;
    }
    zox_tst_check(!open, "[%i] of the ball's [%i] edges are open", open, smooth.faces * 4);
    const float rough = zox_tst_gsm_off(&blocks), near = zox_tst_gsm_off(&smooth);
    zox_tst_check(near < rough * 0.5f, "its corners are [%f] voxels off the ball, [%f] in blocks", near, rough);
    zox_log("[tst] [metric] gpu_smooth [%i] faces, [%.3f] voxels off the ball, [%.3f] in blocks", smooth.faces, near, rough);
    zox_tst_gsm_mesh thin = zox_tst_gsm_make(&mesher, &line, 1);
    int moved = 0;
    for (int i = 0; i < thin.faces * 4; i++) {
        const float4 v = thin.corners[i];
        moved += fabsf(v.x - roundf(v.x)) > 0.21f || fabsf(v.z - roundf(v.z)) > 0.21f || v.y < 7.99f || v.y > 24.01f;
    }
    zox_tst_check(thin.faces > 0 && !moved, "[%i] of the line's [%i] corners went further in than they may", moved, thin.faces * 4);
    int weighted[2];
    const ulong bones[2] = { zox_tst_gsm_bones(&mesher, &ball, 0, &weighted[0]), zox_tst_gsm_bones(&mesher, &ball, 1, &weighted[1]) };
    zox_tst_check(weighted[0] > 0 && weighted[0] == weighted[1] && bones[0] == bones[1], "its bones aren't the blocks': [%i] corners of two, [%i] in blocks",
        weighted[1], weighted[0]);
    free(blocks.corners);
    free(smooth.corners);
    free(thin.corners);
    collapse_VoxelNode(&ball);
    collapse_VoxelNode(&line);
    gpu_mesher_dispose(&mesher);
}

void zox_tsts_chunks3_gpu_smooth() {
    zox_tst_add("gpu_smooth", zox_tst_gpu_mesh_ready, zox_tst_gpu_smooth_check, 30);
    zox_tst_set_args("gpu_smooth", "--window 128x128");
    zox_tst_set_app("gpu_smooth");
    zox_tst_set_setup("gpu_smooth", zox_tst_renderer_setup_or(NULL), 1);
    zox_tst_set_vulkan("gpu_smooth");
}
