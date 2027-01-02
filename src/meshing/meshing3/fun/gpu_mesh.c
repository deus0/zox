// GPU meshing, proof of concept (doc/features/gpu_meshing.md): a voxel octree to a mesh in a compute shader
//  - the chunk's voxels at the meshed depth as a grid with a voxel of border from its 26 neighbours (smooth lighting's
//      grid, lights3/fun/smooth_grid.c), a realm's packed (grid_pack.c), a model's palette places a byte,
//      uploaded, one invocation per voxel reads it
//  - a face into a neighbour chunk shows when its voxel there is air, into a missing chunk as edge_faces says
//  - three stages (gpu_mesh_grid): every face counted (faces_wanted, its own buffer: one the draws read stalls a read
//      back), then, only if they all fit max_faces, each drawn voxel's face next to air (or the chunk's edge, no
//      neighbours yet) claims a slot and writes its 4 vertices and 6 indices, unordered, then the indirect draw
//      command's index count is set: a mesh that didn't fit keeps its last faces and draw (no holes while it grows),
//      its count read back without waiting (gpu_mesh_counted) grows its room (gpu_mesh_room) and it's meshed again.
//      The cpu never counts: a mesh's grid is filled and dispatched, its room known once its count is back
//  - vertices are vec4: xyz the corner in voxels at the meshed depth, w packs (gpu_mesh_vertex_*):
//      a model's voxel, or a realm's block's glow (bits 0-7), direction (8-10), the corner's light (11-18), the corner's
//      side of the face (19-20, bit 19 its +a side, bit 20 its +b side, a and b the face's axes as smooth_face_axes)
//  - lit: the lights grid too (an open node its surface-touching air's mean), each corner's light by smooth lighting's rule
//      (smooth_face_lights): the face's, two edges' and the corner's lights averaged, a corner behind two solid
//      edges is darklight, in a chunk without lights sunlight above and darklight elsewhere
//  - each vertex also gets its face's 4 corner lights in one uint (byte s = corner side s), so a fragment can blend
//      them across the face (gpu_mesh_light_pixel) instead of across its two triangles
//  - the vertex, light and index buffers are plain gl buffers, the command an indirect draw's: gpu_mesher_draw draws
//      the mesh with no copy back to the cpu (tst gpu_mesh_views, gpu_light_views)
//  - meshing at a lower depth than the octree's is a lod: the grid is filled at that depth (a node's value)
//  - what a realm's blocks are (material, glow, height, solidity, tile): a uint each in its grid's list (gpu_mesh_block, grid_pack.c),
//      only those met in it, so the gpu knows no number of a block's and a realm can have as many as it likes
//  - lower blocks (flowing water): a height in eighths (0 full), its top and its sides' tops at it when its top shows (as
//      chunks3 build_textured.c)
//  - a chunk material's mesh (gpu_mesher_set_blocks): only its block material's voxels, faces hidden as cpu sides
//      hide them (block_material_hides); a model's by two 256 bit masks (gpu_mesher_set_material)
//  - textured: each vertex its tilemap uv, the cpu's for that block, direction and corner;
//    liquids instead take the cpu's whole-texture uv (gpu_mesher_set_whole_texture)
//  - colored (gpu_mesher_set_colors, vox models): each vertex its palette colour darkened by ambient occlusion as the
//      cpu's (fun/ao27.c): the face's two edge voxels and its corner voxel past it, see through voxels don't darken
//  - no merging of faces yet
//  - needs compute (OpenGL ES 3.1+, OpenGL 4.3+): gpu_mesher_create returns 0 without it, cpu meshing stays

typedef struct {
    uint program;
    uint voxels;        // the voxels grid, a byte a voxel, wide as packed (grid_pack.c) (binding 0)
    uint command;       // DrawElementsIndirectCommand, its index count 6 a face (binding 1)
    uint count;         // the faces the mesh wanted, read back (binding 8), never drawn from
    uint vertices;      // 4 vec4 a face (binding 2)
    uint indices;       // 6 uints a face (binding 3)
    uint lights;        // the lights grid (binding 4)
    uint vertex_lights; // a uint a vertex: its face's 4 corner lights (binding 5); light_stride 2: two, the sky's then
                        //  blocks' (terrain's)
    byte light_stride;  // uints a vertex in vertex_lights, 0 or 1 one
    byte blocks;        // the lights grid has blocks' light after the sky's (smooth_grid's block), its cells again
    byte wide;          // a realm's: its grid packed, what each block is in its list, its glow in its vertices (gpu_mesher_set_blocks)
    byte material;      // wide: the block material it draws
    uint uvs;           // a realm's tilemap's (24 float2 a look, binding 6), not its own
    uint vertex_uvs;    // a vec2 a vertex, written when uvs are given (binding 7)
    uint vertex_colors; // a uint a vertex, rgb a byte each, written when colored (binding 9)
    byte colored;       // palette given (gpu_mesher_set_colors)
    uint palette[256];  // voxel v's colour, rgb a byte each
    byte ambient;       // ambient occlusion (zox_ambient_occlusion), else each direction a shade (add_voxel_face_colors); 2: its own colour (zox_studio_light)
    uint occludes[8];   // voxels that darken corners, bit v - 1 (solid ones)
    byte sided;         // a model's lod: the lights grid holds each cell's sides that hide (bit d: its side facing d
                        //  all hides at full detail, get_node_sides_all_hide), a face hides by its neighbour's side
    byte skinned;       // a sided model's bones too: the lights grid's second half each cell's bone (255 air), each
                        //  vertex's two bones and weight into vertex_lights, as the cpu's (bones/sys/generate.c)
    uint bones_count;
    uint parents[64];   // each bone's parent's index, a byte each (255 none), 128 more one that hangs (bones' bone_parent_hangs)
    byte greedy;        // a colored mesh's faces merged (fun/greedy.c's rule and order): its faces' keys, each row's runs,
                        //  then quads, three dispatches; its count read back after
    uint scratch;       // greedy: each face's key, bones and run (binding 10)
    size_t scratch_bytes;
    byte smooth;        // a model's corners slid onto the surface through the voxels round them (Smooth Models), not merged
    float4 place;       // colored: its vertices at xyz + voxel * w (a model's space), not lit (no face lights)
    byte textured;      // its blocks' uvs given
    byte whole_texture; // a liquid: each face spans its own texture, not a tilemap tile
    uint max_faces;     // room in the vertex, light and index buffers
    ulong fence;        // after the last mesh, 0 once its count was read (gpu_mesher_counted)
    byte edge_faces;    // faces into a missing chunk, 1: drawn, 0: culled except the top (as cpu sides do with no
                        //  neighbour chunk, build_voxel_sides), 1 by default
    uint vao;           // drawing the vertices and indices, made on the first draw
    uint drawn[8];      // a model's voxels it draws, bit v - 1, all by default (gpu_mesher_set_material)
    uint hides[8];      // voxels that hide its faces, bit v - 1 (block_material_hides), all by default
} GpuMesher;

// a vertex's uints in vertex_lights: two for terrain (the sky's and blocks' corners)
static inline size_t gpu_mesher_light_stride(const GpuMesher* mesher) {
    return mesher->light_stride > 1 ? mesher->light_stride : 1;
}

// lighting for gpu_mesh_grid, as smooth lighting has it (lights3)
typedef struct {
    byte darklight;     // the least light, solids and dark corners
    byte sunlight;      // past the chunk's top
} GpuMeshLighting;

// how gpu_mesher_draw lights a mesh
#define gpu_mesh_light_none 0       // each direction a fixed shade
#define gpu_mesh_light_face 1       // a face's corners averaged, flat
#define gpu_mesh_light_vertex 2     // each corner its light, blended across the face's two triangles (as cpu meshes)
#define gpu_mesh_light_pixel 3      // the 4 corner lights blended across the whole face (bilinear, no diagonal seam)

// what a vertex's w packs
static inline byte gpu_mesh_vertex_voxel(int w) { return w & 255; }     // a model's, a realm's mesh has its block's glow there
static inline byte gpu_mesh_vertex_direction(int w) { return (w >> 8) & 7; }
static inline byte gpu_mesh_vertex_light(int w) { return (w >> 11) & 255; }
static inline byte gpu_mesh_vertex_side(int w) { return (w >> 19) & 3; }

// the indirect draw's count, instances, first, base vertex, base instance
static const uint zox_gpu_mesh_command_reset[5] = { 0, 1, 0, 0, 0 };
// the faces it wants, then those written (a mesh's count buffer, binding 8)
static const uint zox_gpu_mesh_count_reset[2] = { 0, 0 };

// a new mesh's command pair: the shader-written command buffer, and the count buffer read back
static inline guint2 gpu_mesh_command_pair(void) {
    return (guint2) { zox_gpu_storage_buffer(sizeof(zox_gpu_mesh_command_reset), zox_gpu_mesh_command_reset),
        zox_gpu_storage_buffer_read(sizeof(zox_gpu_mesh_count_reset), zox_gpu_mesh_count_reset) };
}

#define zox_gpu_mesh_group_size 4   // invocations a group, per axis

static const char* zox_gpu_mesh_source =
"layout(local_size_x = 4, local_size_y = 4, local_size_z = 4) in;\n"
"layout(std430, binding = 0) readonly buffer Voxels { uint voxels[]; };\n"
"layout(std430, binding = 1) buffer Command { uint index_count; uint instance_count; uint first_index; uint base_vertex; uint base_instance; };\n"
"layout(std430, binding = 8) buffer Count { uint faces_wanted; uint faces_written; };\n"
"layout(std430, binding = 2) buffer Vertices { vec4 vertices[]; };\n"
"layout(std430, binding = 3) writeonly buffer Indices { uint indices[]; };\n"
"layout(std430, binding = 4) readonly buffer Lights { uint lights[]; };\n"
"layout(std430, binding = 5) writeonly buffer VertexLights { uint vertex_lights[]; };\n"
"layout(std430, binding = 6) readonly buffer Uvs { vec2 uvs[]; };\n"
"layout(std430, binding = 7) writeonly buffer VertexUvs { vec2 vertex_uvs[]; };\n"
"layout(std430, binding = 9) buffer VertexColors { uint vertex_colors[]; };\n"
"layout(std430, binding = 10) buffer Scratch { uint scratch[]; };\n"
"uniform int depth;\n"
"uniform uint max_faces;\n"
"uniform int stage;\n"         // 0 counts its faces, 1 writes them if they all fit, 3 to 8 settle a smooth one's corners (smooth_stage), 2 sets the draw (gpu_mesh_grid)
"uniform int lit;\n"
"uniform int edge_faces;\n"
"uniform uint present;\n"
"uniform uint lights_present;\n"
"uniform uint light_stride;\n"     // uints a vertex in vertex_lights: 1, 2 for terrain (its sky's then blocks' corners)
"uniform uint blocks_offset;\n"    // where blocks' light starts in lights (the grid's cells after the sky's), 0 none
"uniform uint darklight;\n"
"uniform uint sunlight;\n"
"uniform int wide;\n"             // a realm's grid, its blocks in its list
"uniform uint cell_bits;\n"       // a cell of the grid, 8 a model's, else as packed (grid_pack.c)
"uniform uint cells_at;\n"        // where they start in voxels, after the list
"uniform uint kinds;\n"           // in the list, 0 a model's: a cell is the voxel itself
"uniform uint material;\n"        // wide: the block material it draws
"uniform uint drawn[8];\n"
"uniform uint hides[8];\n"
"uniform int textured;\n"
"uniform int whole_texture;\n"
"uniform vec2 whole_uvs[24];\n"
"uniform uint face_corners[24];\n"
"uniform int colored;\n"
"uniform uint palette[256];\n"
"uniform uint occludes[8];\n"
"uniform vec4 place;\n"
"uniform int ambient;\n"
"uniform int sided;\n"
"uniform int greedy;\n"
"uniform int is_smooth;\n"
"uniform uint smooth_slots;\n"     // its table's, a power of two
"uniform int smooth_step;\n"
"uniform vec4 smooth_settling;\n"     // x how far a step goes, y the pull back to the voxels' own corners, z 1 the second time
"uniform int skinned;\n"
"uniform uint bones_count;\n"
"uniform uint parents[64];\n"
"\n"
"// byte i of a grid, word the uint it's in (i >> 2). Its shift is never (i & 3) * 8: NVIDIA's compiler (Vulkan, Windows\n"
"//  581.80) then took p's own shift for the cell above it, and tops were drawn or left out by the wrong cell\n"
"//  (doc/modules/vulkan.md)\n"
"uint byte_of(uint word, uint i) {\n"
"    return (word >> ((i << 3) & 31u)) & 255u;\n"
"}\n"
"\n"
"// what a realm's voxel is (gpu_mesh_block), as voxel_at gives it: air's is 0\n"
"uint block_of(uint v) {\n"
"    return wide != 0 ? v : 0u;\n"
"}\n"
"\n"
"// a lower block's height in eighths (flowing water), 0 full\n"
"uint height_of(uint v) {\n"
"    return (block_of(v) >> 16) & 15u;\n"
"}\n"
"\n"
"// does this mesh draw voxel v: its block's material is the mesh's, or a model's bit v - 1\n"
"bool is_drawn(uint v) {\n"
"    if (v == 0u) {\n"
"        return false;\n"
"    }\n"
"    if (wide != 0) {\n"
"        return (block_of(v) & 255u) == material;\n"
"    }\n"
"    uint i = v - 1u;\n"
"    return ((drawn[i >> 5] >> (i & 31u)) & 1u) != 0u;\n"
"}\n"
"\n"
"// does voxel v hide this mesh's faces (block_material_hides), a model's bit v - 1\n"
"bool hides_face(uint v) {\n"
"    if (v == 0u) {\n"
"        return false;\n"
"    }\n"
"    if (wide != 0) {\n"
"        uint beside = block_of(v) & 255u;\n"
"        return beside == " zox_ao_string(zox_block_material_solid) "u || (beside != 0u && beside == material);\n"
"    }\n"
"    uint i = v - 1u;\n"
"    return ((hides[i >> 5] >> (i & 31u)) & 1u) != 0u;\n"
"}\n"
"\n"
"// a merged face (greedy_emit): counted (stage 0), or its slot to write (stage 1, every face fitting: main returns first\n"
"//  when they don't), -1 none to write\n"
"int face_slot() {\n"
"    if (stage == 0) {\n"
"        atomicAdd(faces_wanted, 1u);\n"
"        return -1;\n"
"    }\n"
"    return int(atomicAdd(faces_written, 1u));\n"
"}\n"
"\n"

"bool outside(ivec3 p) {\n"
"    return any(lessThan(p, ivec3(0))) || any(greaterThanEqual(p, ivec3(1 << depth)));\n"
"}\n"
"\n"
"// the nearby chunk p is in (OCTREE_INDEX), p at most a voxel past the chunk\n"
"uint chunk_of(ivec3 p) {\n"
"    ivec3 s = ivec3(greaterThanEqual(p, ivec3(1 << depth))) - ivec3(lessThan(p, ivec3(0)));\n"
"    return uint((s.z + 1) * 9 + (s.y + 1) * 3 + (s.x + 1));\n"
"}\n"
"\n"
"// p's place in the grids: x then y then z, a voxel of border\n"
"uint cell(ivec3 p) {\n"
"    int length = (1 << depth) + 2;\n"
"    return uint(((p.x + 1) * length + p.y + 1) * length + p.z + 1);\n"
"}\n"
"\n"
"// the voxel at p, a missing chunk's air: a realm's what its block is, from its list; a model's the voxel itself; shifted as byte_of's\n"
"uint voxel_at(ivec3 p) {\n"
"    uint bit = cell(p) * cell_bits;\n"
"    uint v = (voxels[cells_at + (bit >> 5)] >> (bit & 31u)) & ((1u << cell_bits) - 1u);\n"
"    if (kinds != 0u) {\n"
"        v = voxels[cells_at - kinds + v];\n"
"    }\n"
"    return v;\n"
"}\n"
"\n"
"// is p in a chunk that isn't there\n"
"bool missing(ivec3 p) {\n"
"    return ((present >> chunk_of(p)) & 1u) == 0u;\n"
"}\n"
"\n"
"// the light at p in the lights from base (0 the sky's, blocks_offset blocks'), past in a chunk without lights\n"
"uint light_in(ivec3 p, uint past, uint base) {\n"
"    if (((lights_present >> chunk_of(p)) & 1u) == 0u) {\n"
"        return past;\n"
"    }\n"
"    uint i = cell(p) + base;\n"
"    return byte_of(lights[i >> 2], i);\n"
"}\n"
"\n"
"// the sky's light at p, past (sunlight above, darklight elsewhere) in a chunk without lights\n"
"uint light_at(ivec3 p, uint past) {\n"
"    return light_in(p, past, 0u);\n"
"}\n"
"\n"
"// stops light: a voxel the realm calls solid (a missing chunk is air)\n"
"bool solid_at(ivec3 p) {\n"
"    return ((block_of(voxel_at(p)) >> 20) & 3u) != 0u;\n"
"}\n"
"\n"
"// a door's part: stops light only while shut, no cube (smooth_is_seal)\n"
"bool seal_at(ivec3 p) {\n"
"    return ((block_of(voxel_at(p)) >> 20) & 3u) == 2u;\n"
"}\n"
"\n"
"// left right down up back front (direction_left..direction_front)\n"
"const ivec3 directions[6] = ivec3[6](ivec3(-1, 0, 0), ivec3(1, 0, 0), ivec3(0, -1, 0), ivec3(0, 1, 0), ivec3(0, 0, -1), ivec3(0, 0, 1));\n"
"// a face's two axes along it (smooth_face_axes)\n"
"const int axis_a[6] = int[6](1, 1, 0, 0, 0, 0);\n"
"const int axis_b[6] = int[6](2, 2, 2, 2, 1, 1);\n"
"// each face's corners, counter clockwise seen from outside\n"
"const vec3 corners[24] = vec3[24](\n"
"    vec3(0, 0, 0), vec3(0, 0, 1), vec3(0, 1, 1), vec3(0, 1, 0),\n"
"    vec3(1, 0, 0), vec3(1, 1, 0), vec3(1, 1, 1), vec3(1, 0, 1),\n"
"    vec3(0, 0, 0), vec3(1, 0, 0), vec3(1, 0, 1), vec3(0, 0, 1),\n"
"    vec3(0, 1, 0), vec3(0, 1, 1), vec3(1, 1, 1), vec3(1, 1, 0),\n"
"    vec3(0, 0, 0), vec3(0, 1, 0), vec3(1, 1, 0), vec3(1, 0, 0),\n"
"    vec3(0, 0, 1), vec3(1, 0, 1), vec3(1, 1, 1), vec3(0, 1, 1));\n"
"\n"
"ivec3 unit(int axis) {\n"
"    return ivec3(axis == 0 ? 1 : 0, axis == 1 ? 1 : 0, axis == 2 ? 1 : 0);\n"
"}\n"
"\n"
"// a face's 4 corner lights from base's lights (light_in), byte s the corner on side s (bit 0 its +a side, bit 1 its\n"
"//  +b side); past_up, past_side past the world: the sky's sunlight above and darklight round, blocks' none\n"
"uint face_lights_in(ivec3 p, int d, uint base, uint past_up, uint past_side) {\n"
"    uint past = d == 3 ? past_up : past_side;\n"
"    ivec3 f = p + directions[d];\n"
"    ivec3 a = unit(axis_a[d]);\n"
"    ivec3 b = unit(axis_b[d]);\n"
"    uint face_light = light_in(f, past, base);\n"
"    // into a door's part: flat, the darkest open air across it (smooth_seal_light)\n"
"    if (seal_at(f)) {\n"
"        uint darkest = 256u;\n"
"        for (int sa = -1; sa <= 1; sa++) {\n"
"            for (int sb = -1; sb <= 1; sb++) {\n"
"                ivec3 q = f + a * sa + b * sb;\n"
"                if ((sa != 0 || sb != 0) && !solid_at(q) && !seal_at(q)) {\n"
"                    darkest = min(darkest, light_in(q, past, base));\n"
"                }\n"
"            }\n"
"        }\n"
"        uint sealed = darkest > 255u ? face_light : darkest;\n"
"        return sealed | (sealed << 8) | (sealed << 16) | (sealed << 24);\n"
"    }\n"
"    uint corners_light = 0u;\n"
"    for (int s = 0; s < 4; s++) {\n"
"        ivec3 edge_a = f + a * ((s & 1) != 0 ? 1 : -1);\n"
"        ivec3 edge_b = f + b * ((s & 2) != 0 ? 1 : -1);\n"
"        ivec3 corner = edge_a + edge_b - f;\n"
"        uint corner_light = solid_at(edge_a) && solid_at(edge_b) ? darklight : light_in(corner, past, base);\n"
"        uint light = (face_light + light_in(edge_a, past, base) + light_in(edge_b, past, base) + corner_light) / 4u;\n"
"        corners_light |= light << (8 * s);\n"
"    }\n"
"    return corners_light;\n"
"}\n"
"\n"
"// a face's 4 corner sky lights (face_lights_in)\n"
"uint face_lights(ivec3 p, int d) {\n"
"    return face_lights_in(p, d, 0u, sunlight, darklight);\n"
"}\n"
"\n"
"// darkens a corner (ambient occlusion): a voxel that occludes, bit v - 1\n"
"uint occludes_at(ivec3 p) {\n"
"    uint v = voxel_at(p);\n"
"    uint i = v - 1u;\n"
"    return v != 0u && ((occludes[i >> 5] >> (i & 31u)) & 1u) != 0u ? 1u : 0u;\n"
"}\n"
"\n"
"// a corner's colour, as the cpu's (add_voxel_face_colors_ao_27): its two edge voxels and the corner voxel past the face\n"
"// without ambient occlusion each direction a shade (add_voxel_face_colors): left right down up back front\n"
"const float unlit_shades[6] = float[6](0.55, 0.76, 0.33, 1.0, 0.66, 0.44);\n"
"\n"
"uint corner_color(uint color, ivec3 p, int d, int s) {\n"
"    if (ambient == 2) {\n"
"        return color;\n"
"    }\n"
"    if (ambient == 0) {\n"
"        uint shaded = color & 0xFF000000u;\n"
"        for (int k = 0; k < 3; k++) {\n"
"            shaded |= min(uint(float((color >> (8 * k)) & 255u) * unlit_shades[d]), 255u) << (8 * k);\n"
"        }\n"
"        return shaded;\n"
"    }\n"
"    ivec3 f = p + directions[d];\n"
"    ivec3 edge_a = f + unit(axis_a[d]) * ((s & 1) != 0 ? 1 : -1);\n"
"    ivec3 edge_b = f + unit(axis_b[d]) * ((s & 2) != 0 ? 1 : -1);\n"
"    uint n1 = occludes_at(edge_a);\n"
"    uint n2 = occludes_at(edge_b);\n"
"    uint n3 = occludes_at(edge_a + edge_b - f);\n"
"    uint count = n1 + n2 + n3;\n"
"    float ao = (n1 + n2 == 2u || count == 3u) ? " zox_ao_string(ao_corner_darkness) " : (count == 2u ? "
    zox_ao_string(ao_edge_darkness) " : (count == 1u ? " zox_ao_string(ao_small_darkness) " : "
    zox_ao_string(ao_no_neighbors) "));\n"
"    uint result = color & 0xFF000000u;\n"
"    for (int k = 0; k < 3; k++) {\n"
"        float c = float((color >> (8 * k)) & 255u) * ao;\n"
"        result |= min(uint(c), 255u) << (8 * k);\n"
"    }\n"
"    return result;\n"
"}\n"
"\n"
"// a cell's bone (255 air), the lights grid's second half (skinned)\n"
"uint bone_at(ivec3 p) {\n"
"    int length = (1 << depth) + 2;\n"
"    uint i = cell(p) + uint((length * length * length + 3) & ~3);\n"
"    return byte_of(lights[i >> 2], i);\n"
"}\n"
"\n"
"uint parent_of(uint b) {\n"
"    return byte_of(parents[b >> 2], b);\n"
"}\n"
"\n"
"bool bones_joined(uint x, uint y) {\n"
"    uint a = parent_of(x), b = parent_of(y);\n"
"    return x < bones_count && y < bones_count && ((a & 127u) == y || (b & 127u) == x || ((a & b & 128u) != 0u && a != 255u && b != 255u));\n"
"}\n"
"\n"
"// a vertex's bones (bone_parts_vertex): of its corner's 8 cells' bones joined to its face's (through each other too),\n"
"//  the two most of them are, weighted by their counts: { bone, other bone, its weight, 0 }\n"
"uint corner_bones(ivec3 k, uint bone) {\n"
"    uint kinds[8];\n"
"    uint counts[8];\n"
"    bool joined[8];\n"
"    int count = 0;\n"
"    for (int i = 0; i < 8; i++) {\n"
"        uint at = bone_at(k + ivec3(-1 + (i & 1), -1 + ((i >> 1) & 1), -1 + ((i >> 2) & 1)));\n"
"        if (at == 255u) {\n"
"            continue;\n"
"        }\n"
"        int j = 0;\n"
"        while (j < count && kinds[j] != at) {\n"
"            j++;\n"
"        }\n"
"        if (j == count) {\n"
"            kinds[count] = at;\n"
"            counts[count] = 0u;\n"
"            joined[count] = at == bone;\n"
"            count++;\n"
"        }\n"
"        counts[j]++;\n"
"    }\n"
"    bool found = false;\n"
"    for (int i = 0; i < count; i++) {\n"
"        found = found || joined[i];\n"
"    }\n"
"    for (int i = 0; i < count && !found; i++) {\n"
"        joined[i] = true;\n"
"    }\n"
"    for (bool grew = true; grew;) {\n"
"        grew = false;\n"
"        for (int i = 0; i < count; i++) {\n"
"            for (int j = 0; j < count && !joined[i]; j++) {\n"
"                if (joined[j] && bones_joined(kinds[i], kinds[j])) {\n"
"                    joined[i] = true;\n"
"                    grew = true;\n"
"                }\n"
"            }\n"
"        }\n"
"    }\n"
"    // (parts that aren't joined meeting there: the one between them alone)\n"
"    int between = -1;\n"
"    int most = 0;\n"
"    bool apart = false;\n"
"    for (int i = 0; i < count; i++) {\n"
"        int beside = 0;\n"
"        for (int j = 0; j < count && joined[i]; j++) {\n"
"            bool linked = joined[j] && i != j && bones_joined(kinds[i], kinds[j]);\n"
"            beside += linked ? 1 : 0;\n"
"            apart = apart || (joined[j] && i != j && !linked);\n"
"        }\n"
"        if (beside > 0 && (between < 0 || beside > most || (beside == most && kinds[i] < kinds[between]))) {\n"
"            between = i;\n"
"            most = beside;\n"
"        }\n"
"    }\n"
"    if (apart) {\n"
"        return kinds[between] | (kinds[between] << 8);\n"
"    }\n"
"    int first = -1;\n"
"    int second = -1;\n"
"    for (int i = 0; i < count; i++) {\n"
"        if (!joined[i]) {\n"
"            continue;\n"
"        }\n"
"        if (first < 0 || counts[i] > counts[first] || (counts[i] == counts[first] && kinds[i] < kinds[first])) {\n"
"            second = first;\n"
"            first = i;\n"
"        } else if (second < 0 || counts[i] > counts[second] || (counts[i] == counts[second] && kinds[i] < kinds[second])) {\n"
"            second = i;\n"
"        }\n"
"    }\n"
"    if (first < 0) {\n"
"        return bone | (bone << 8);\n"
"    }\n"
"    if (second < 0) {\n"
"        return kinds[first] | (kinds[first] << 8);\n"
"    }\n"
"    int low = kinds[first] < kinds[second] ? first : second;\n"
"    uint total = counts[first] + counts[second];\n"
"    uint low_weight = (255u * counts[low] + total / 2u) / total;\n"
"    int lead = kinds[second] == bone ? second : first;\n"
"    int other = lead == first ? second : first;\n"
"    uint weight = other == low ? low_weight : 255u - low_weight;\n"
"    return kinds[lead] | (kinds[other] << 8) | (weight << 16);\n"
"}\n"
"\n"
"// does a voxel's face that way show: into a missing chunk as edge_faces says (the top always), else unless hidden\n"
"bool face_shows(ivec3 p, int d) {\n"
"    ivec3 n = p + directions[d];\n"
"    if (outside(n) && missing(n)) {\n"
"        return edge_faces != 0 || d == 3;\n"
"    }\n"
"    if (sided != 0) {\n"
"        uint i = cell(n);\n"
"        uint sides = byte_of(lights[i >> 2], i);\n"
"        return ((sides >> uint(d ^ 1)) & 1u) == 0u;\n"
"    }\n"
"    return !hides_face(voxel_at(n));\n"
"}\n"
"// greedy (colored): a face's corners, its colours and bones; false if it doesn't show\n"
"bool greedy_face(ivec3 p, int d, out uint colours[4], out uint bones[4]) {\n"
"    uint voxel = voxel_at(p);\n"
"    if (outside(p) || !is_drawn(voxel) || !face_shows(p, d)) {\n"
"        return false;\n"
"    }\n"
"    uint face_bone = 0u;\n"
"    if (skinned != 0) {\n"
"        face_bone = bone_at(p);\n"
"        face_bone = face_bone != 255u ? face_bone : bone_at(p + directions[d]);\n"
"        face_bone = face_bone != 255u ? face_bone : 0u;\n"
"    }\n"
"    for (int c = 0; c < 4; c++) {\n"
"        vec3 corner = corners[d * 4 + c];\n"
"        int s = (corner[axis_a[d]] > 0.5 ? 1 : 0) | (corner[axis_b[d]] > 0.5 ? 2 : 0);\n"
"        colours[c] = corner_color(palette[voxel], p, d, s);\n"
"        bones[c] = skinned != 0 ? corner_bones(p + ivec3(corner), face_bone) : 0u;\n"
"    }\n"
"    return true;\n"
"}\n"
"\n"
"bool greedy_uniform(uint colours[4], uint bones[4]) {\n"
"    return colours[1] == colours[0] && colours[2] == colours[0] && colours[3] == colours[0] &&\n"
"        bones[1] == bones[0] && bones[2] == bones[0] && bones[3] == bones[0];\n"
"}\n"
"\n"
"// a slice's cell: slice along its normal, u and v along its face's axes\n"
"ivec3 greedy_cell(int d, int slice, int u, int v) {\n"
"    ivec3 p = ivec3(0);\n"
"    p[d >> 1] = slice;\n"
"    p[axis_a[d]] = u;\n"
"    p[axis_b[d]] = v;\n"
"    return p;\n"
"}\n"
"\n"
"// one corner c of a quad's (greedy_emit), its vertex v: a call a corner, never a loop over them. Adreno 750 (Xiaomi 14) stored\n"
"//  zero places for corners 1 to 3 of a loop's (doc/features/voxel_meshing.md, Android bugs), as emit_vertex\n"
"void greedy_vertex(uint v, int c, ivec3 p, int d, int w, int h, uint colour, uint bone) {\n"
"    vec3 corner = corners[d * 4 + c];\n"
"    if (corner[axis_a[d]] > 0.5) {\n"
"        corner[axis_a[d]] = float(w);\n"
"    }\n"
"    if (corner[axis_b[d]] > 0.5) {\n"
"        corner[axis_b[d]] = float(h);\n"
"    }\n"
"    vertices[v + uint(c)] = vec4(place.xyz + (vec3(p) + corner) * place.w, float(d) * 256.0);\n"
"    vertex_colors[v + uint(c)] = colour;\n"
"    if (skinned != 0) {\n"
"        vertex_lights[v + uint(c)] = bone;\n"
"    }\n"
"}\n"
"\n"
"// a quad w by h from p's face, its corners' values\n"
"void greedy_emit(ivec3 p, int d, int w, int h, uint colours[4], uint bones[4]) {\n"
"    int slot = face_slot();\n"
"    if (slot < 0) {\n"
"        return;\n"
"    }\n"
"    uint face = uint(slot);\n"
"    uint v = face * 4u;\n"
"    greedy_vertex(v, 0, p, d, w, h, colours[0], bones[0]);\n"
"    greedy_vertex(v, 1, p, d, w, h, colours[1], bones[1]);\n"
"    greedy_vertex(v, 2, p, d, w, h, colours[2], bones[2]);\n"
"    greedy_vertex(v, 3, p, d, w, h, colours[3], bones[3]);\n"
"    uint i = face * 6u;\n"
"    indices[i] = v;\n"
"    indices[i + 1u] = v + 1u;\n"
"    indices[i + 2u] = v + 2u;\n"
"    indices[i + 3u] = v;\n"
"    indices[i + 4u] = v + 2u;\n"
"    indices[i + 5u] = v + 3u;\n"
"}\n"
"\n"
"// greedy's keys (pass 1, a voxel an invocation): each face's 3 uints in scratch: its colour (its glow the top byte),\n"
"//  its bones, and its flags and run: bit 30 its corners alike, bit 31 uneven (its own quad), the low 16 its run's width\n"
"//  (pass 2) if it starts one; 0 no face\n"
"uint greedy_key_index(ivec3 p, int d) {\n"
"    int size = 1 << depth;\n"
"    return uint(((d * size + p.x) * size + p.y) * size + p.z) * 3u;\n"
"}\n"
"\n"
"void greedy_keys() {\n"
"    ivec3 p = ivec3(gl_GlobalInvocationID);\n"
"    if (outside(p)) {\n"
"        return;\n"
"    }\n"
"    uint colours[4];\n"
"    uint bones[4];\n"
"    for (int d = 0; d < 6; d++) {\n"
"        uint k = greedy_key_index(p, d);\n"
"        scratch[k] = 0u;\n"
"        if (!greedy_face(p, d, colours, bones)) {\n"
"            scratch[k + 2u] = 0u;\n"
"        } else if (greedy_uniform(colours, bones)) {\n"
"            scratch[k] = colours[0];\n"
"            scratch[k + 1u] = bones[0];\n"
"            scratch[k + 2u] = 1u << 30;\n"
"        } else {\n"
"            scratch[k + 2u] = 1u << 31;\n"
"        }\n"
"    }\n"
"}\n"
"\n"
"// faces at k and l merge: both uniform, the same colour and bones\n"
"bool greedy_matches(uint k, uint l) {\n"
"    return (scratch[k + 2u] & (1u << 30)) != 0u && (scratch[l + 2u] & (1u << 30)) != 0u &&\n"
"        scratch[k] == scratch[l] && scratch[k + 1u] == scratch[l + 1u];\n"
"}\n"
"\n"
"// a row's invocation: x its row (v), y its slice, z its direction; false past the grid\n"
"bool greedy_row(out int v, out int slice, out int d) {\n"
"    v = int(gl_GlobalInvocationID.x);\n"
"    slice = int(gl_GlobalInvocationID.y);\n"
"    d = int(gl_GlobalInvocationID.z);\n"
"    int size = 1 << depth;\n"
"    return d < 6 && v < size && slice < size;\n"
"}\n"
"\n"
"// pass 2, a row each: its runs, the longest strips of matching faces, each's width at its first face (fun/greedy.c)\n"
"void greedy_runs() {\n"
"    int v, slice, d;\n"
"    if (!greedy_row(v, slice, d)) {\n"
"        return;\n"
"    }\n"
"    int size = 1 << depth;\n"
"    for (int u = 0; u < size;) {\n"
"        uint k = greedy_key_index(greedy_cell(d, slice, u, v), d);\n"
"        if ((scratch[k + 2u] & (1u << 30)) == 0u) {\n"
"            u++;\n"
"            continue;\n"
"        }\n"
"        int w = 1;\n"
"        while (u + w < size && greedy_matches(k, greedy_key_index(greedy_cell(d, slice, u + w, v), d))) {\n"
"            w++;\n"
"        }\n"
"        scratch[k + 2u] = (1u << 30) | uint(w);\n"
"        u += w;\n"
"    }\n"
"}\n"
"\n"
"// pass 3, a row each: a run starts a quad unless the row before has the same one, growing down rows that do; an\n"
"//  uneven face is its own quad\n"
"void greedy_quads() {\n"
"    int v, slice, d;\n"
"    if (!greedy_row(v, slice, d)) {\n"
"        return;\n"
"    }\n"
"    int size = 1 << depth;\n"
"    uint colours[4];\n"
"    uint bones[4];\n"
"    for (int u = 0; u < size; u++) {\n"
"        ivec3 p = greedy_cell(d, slice, u, v);\n"
"        uint k = greedy_key_index(p, d);\n"
"        if ((scratch[k + 2u] & (1u << 31)) != 0u) {\n"
"            greedy_face(p, d, colours, bones);\n"
"            greedy_emit(p, d, 1, 1, colours, bones);\n"
"            continue;\n"
"        }\n"
"        uint w = scratch[k + 2u] & 0xFFFFu;\n"
"        if (w == 0u) {\n"
"            continue;\n"
"        }\n"
"        if (v > 0) {\n"
"            uint above = greedy_key_index(greedy_cell(d, slice, u, v - 1), d);\n"
"            if ((scratch[above + 2u] & 0xFFFFu) == w && greedy_matches(k, above)) {\n"
"                continue;\n"
"            }\n"
"        }\n"
"        int h = 1;\n"
"        while (v + h < size) {\n"
"            uint below = greedy_key_index(greedy_cell(d, slice, u, v + h), d);\n"
"            if ((scratch[below + 2u] & 0xFFFFu) != w || !greedy_matches(k, below)) {\n"
"                break;\n"
"            }\n"
"            h++;\n"
"        }\n"
"        uint c = scratch[k];\n"
"        uint b = scratch[k + 1u];\n"
"        colours = uint[4](c, c, c, c);\n"
"        bones = uint[4](b, b, b, b);\n"
"        greedy_emit(p, d, int(w), h, colours, bones);\n"
"    }\n"
"}\n"
"uint border_sample(uint index) {\n"
"    return byte_of(voxels[index >> 2], index);\n"
"}\n"
"uint subface_lights(uint lights4, ivec2 sub, int k) {\n"
"    vec4 light = vec4(lights4 & 255u, (lights4 >> 8) & 255u, (lights4 >> 16) & 255u, lights4 >> 24);\n"
"    uint packed_light = 0u;\n"
"    for (int s = 0; s < 4; s++) {\n"
"        vec2 ab = vec2(sub + ivec2(s & 1, s >> 1)) / float(k);\n"
"        float value = mix(mix(light.x, light.y, ab.x), mix(light.z, light.w, ab.x), ab.y);\n"
"        packed_light |= uint(value) << (8*s);\n"
"    }\n"
"    return packed_light;\n"
"}\n"
"// A smooth model: its corners settle between those they're joined to, as the cpu's marching points do (marching3/fun/surface.c)\n"
"//  - each corner once, in a table in scratch (its place a hash): the surface's own, whatever the cube it's in\n"
"//  - settling shrinks it (a ball by a quarter of a voxel), so it settles twice: what the first took settles too, and is given back\n"
"//  - a few steps, each looking a step back too (Chebyshev's), get as far as many plain ones. Every step reads the last one's, so it's the\n"
"//     same each time\n"
"//  - none goes over half a voxel, less where it is thin, so a finger or a gap a voxel wide stays, and none along a wall it is in\n"
"const uint smooth_words = 14u;      // a corner's: its place, the 6 beside it, how far it may go, where it is and was (2 each), its first settling\n"
"const uint smooth_none = 0xFFFFFFFFu;\n"
"\n"
"uint smooth_invocation() {\n"
"    return gl_WorkGroupID.x * 64u + gl_LocalInvocationIndex;\n"
"}\n"
"\n"
"// a place's slot, its own or the empty one it'd take\n"
"uint smooth_slot(ivec3 k, bool adds) {\n"
"    uint key = uint(k.x) | (uint(k.y) << 9) | (uint(k.z) << 18);\n"
"    uint slot = (key * 2654435761u) >> 7;\n"
"    for (uint i = 0u; i < smooth_slots; i++) {\n"
"        uint at = (slot + i) & (smooth_slots - 1u);\n"
"        uint there = scratch[at * smooth_words];\n"
"        if (there == smooth_none && adds) {\n"
"            there = atomicCompSwap(scratch[at * smooth_words], smooth_none, key);\n"
"            there = there == smooth_none ? key : there;\n"
"        }\n"
"        if (there == key) {\n"
"            return at;\n"
"        }\n"
"        if (there == smooth_none) {\n"
"            break;\n"
"        }\n"
"    }\n"
"    return smooth_none;\n"
"}\n"
"\n"
"ivec3 smooth_corner_of(uint v) {\n"
"    return ivec3(round((vertices[v].xyz - place.xyz) / place.w));\n"
"}\n"
"\n"
"bool smooth_full(ivec3 p) {\n"
"    return !outside(p) && voxel_at(p) != 0u;\n"
"}\n"
"\n"
"// an offset, up to two voxels each way, and what it was\n"
"vec3 smooth_read(uint at) {\n"
"    return vec3(unpackSnorm2x16(scratch[at]), unpackSnorm2x16(scratch[at + 1u]).x) * 2.0;\n"
"}\n"
"\n"
"void smooth_write(uint at, vec3 off) {\n"
"    scratch[at] = packSnorm2x16(off.xy * 0.5);\n"
"    scratch[at + 1u] = packSnorm2x16(vec2(off.z * 0.5, 0.0));\n"
"}\n"
"\n"
"// how far each way, up to half a voxel\n"
"uint smooth_pack(vec3 off) {\n"
"    uvec3 o = uvec3(round((off + 0.5) * 1022.0));\n"
"    return o.x | (o.y << 10) | (o.z << 20);\n"
"}\n"
"\n"
"vec3 smooth_unpack(uint o) {\n"
"    return vec3(uvec3(o, o >> 10, o >> 20) & 1023u) / 1022.0 - 0.5;\n"
"}\n"
"\n"
"// is the side from a corner to the next on the surface: the 4 voxels round it aren't alike\n"
"bool smooth_joined(ivec3 k, int d) {\n"
"    ivec3 a = unit(axis_a[d]), b = unit(axis_b[d]), p = k + min(directions[d], ivec3(0));\n"
"    bool first = smooth_full(p);\n"
"    return smooth_full(p - a) != first || smooth_full(p - b) != first || smooth_full(p - a - b) != first;\n"
"}\n"
"\n"
"// how far a corner may go along an axis: what's solid or empty there, on either side, a voxel or two thick\n"
"float smooth_far(ivec3 k, int axis) {\n"
"    ivec3 along = unit(axis), a = unit((axis + 1) % 3), b = unit((axis + 2) % 3);\n"
"    float far = 0.0;\n"
"    for (int i = 0; i < 4; i++) {\n"
"        ivec3 p = k - a * (i & 1) - b * (i >> 1);\n"
"        bool over = smooth_full(p), under = smooth_full(p - along);\n"
"        if (over == under) {\n"
"            continue;\n"
"        }\n"
"        if (smooth_full(p + along) != over || smooth_full(p - along * 2) != under) {\n"
"            return 0.15;\n"
"        }\n"
"        bool two = smooth_full(p + along * 2) != over || smooth_full(p - along * 3) != under;\n"
"        far = min(far > 0.0 ? far : 1.0, two ? 0.35 : 0.5);\n"
"    }\n"
"    return far;\n"
"}\n"
"\n"
"void smooth_joins() {\n"
"    uint slot = smooth_invocation() * smooth_words;\n"
"    uint key = slot < smooth_slots * smooth_words ? scratch[slot] : smooth_none;\n"
"    if (key == smooth_none) {\n"
"        return;\n"
"    }\n"
"    ivec3 k = ivec3(key & 511u, (key >> 9) & 511u, key >> 18);\n"
"    for (int d = 0; d < 6; d++) {\n"
"        scratch[slot + 1u + uint(d)] = smooth_joined(k, d) ? smooth_slot(k + directions[d], false) : smooth_none;\n"
"    }\n"
"    scratch[slot + 7u] = smooth_pack(vec3(smooth_far(k, 0), smooth_far(k, 1), smooth_far(k, 2)));\n"
"    for (uint i = 8u; i < smooth_words; i++) {\n"
"        scratch[slot + i] = 0u;\n"
"    }\n"
"}\n"
"\n"
"// a step: a corner goes to the middle of those beside it, pulled back a little to its voxels' own. The second time (smooth_settling.z)\n"
"//  it's what the first took that settles, and the two together go no further than it may. keeps: the first's kept, all at 0 again\n"
"void smooth_settle(bool keeps) {\n"
"    uint slot = smooth_invocation() * smooth_words;\n"
"    if (slot >= smooth_slots * smooth_words || scratch[slot] == smooth_none) {\n"
"        return;\n"
"    }\n"
"    vec3 far = smooth_unpack(scratch[slot + 7u]);\n"
"    if (keeps) {\n"
"        smooth_write(slot + 12u, smooth_read(slot + 8u));\n"
"        smooth_write(slot + 8u, vec3(0.0));\n"
"        smooth_write(slot + 10u, vec3(0.0));\n"
"        return;\n"
"    }\n"
"    uint from = 8u + uint(smooth_step & 1) * 2u, to = 18u - from;\n"
"    bool again = smooth_settling.z > 0.5;\n"
"    vec3 sum = vec3(0.0);\n"
"    float count = 0.0;\n"
"    for (int d = 0; d < 6; d++) {\n"
"        uint beside = scratch[slot + 1u + uint(d)];\n"
"        if (beside != smooth_none) {\n"
"            sum += smooth_read(beside * smooth_words + from) + (again ? vec3(0.0) : vec3(directions[d]));\n"
"            count += 1.0;\n"
"        }\n"
"    }\n"
"    vec3 first = smooth_read(slot + 12u), middle = count > 0.0 ? sum / count * (1.0 - smooth_settling.y) : vec3(0.0);\n"
"    vec3 off = mix(smooth_read(slot + to), middle - first * smooth_settling.y, smooth_settling.x);\n"
"    off = again ? clamp(first + off, -far, far) - first : off * step(vec3(0.01), far);\n"
"    smooth_write(slot + to, off);\n"
"}\n"
"\n"
"// its colour with no light else (ambient not 2): by the way it faces, softer than a voxel's faces' (marching_shade)\n"
"uint smooth_color(uint color, ivec3 k) {\n"
"    if (ambient == 2) {\n"
"        return color;\n"
"    }\n"
"    vec3 way = vec3(0.0);\n"
"    for (int i = 0; i < 64; i++) {\n"
"        ivec3 off = ivec3(i & 3, (i >> 2) & 3, i >> 4) - 2;\n"
"        way -= smooth_full(k + off) ? normalize(vec3(off) + 0.5) : vec3(0.0);\n"
"    }\n"
"    way = dot(way, way) > 0.0001 ? normalize(way) : vec3(0.0, 1.0, 0.0);\n"
"    vec3 part = way * way;\n"
"    float shade = 0.6 + 0.4 * (part.x * (way.x > 0.0 ? 0.76 : 0.55) + part.y * (way.y > 0.0 ? 1.0 : 0.33) + part.z * (way.z > 0.0 ? 0.44 : 0.66));\n"
"    uint result = color & 0xFF000000u;\n"
"    for (int i = 0; i < 3; i++) {\n"
"        result |= uint(float((color >> (8 * i)) & 255u) * shade) << (8 * i);\n"
"    }\n"
"    return result;\n"
"}\n"
"\n"
"// a smooth model's stages, once its faces are written: 3 its table emptied, 4 its corners put in, 5 joined, 6 a step settled, 8 its first\n"
"//  settling kept for the second, 7 its\n"
"//  faces' corners put where they settled. A corner an invocation, not a voxel: most have none\n"
"void smooth_stage() {\n"
"    uint v = smooth_invocation();\n"
"    if (stage == 3) {\n"
"        if (v < smooth_slots) scratch[v * smooth_words] = smooth_none;\n"
"    } else if (stage == 5) {\n"
"        smooth_joins();\n"
"    } else if (stage == 6) {\n"
"        smooth_settle(false);\n"
"    } else if (stage == 8) {\n"
"        smooth_settle(true);\n"
"    } else if (v < faces_written * 4u) {\n"
"        ivec3 k = smooth_corner_of(v);\n"
"        uint slot = smooth_slot(k, stage == 4);\n"
"        if (stage == 7 && slot != smooth_none) {\n"
"            vertices[v].xyz = place.xyz + (vec3(k) + smooth_read(slot * smooth_words + 8u) + smooth_read(slot * smooth_words + 12u)) * place.w;\n"
"            vertex_colors[v] = smooth_color(vertex_colors[v], k);\n"
"        }\n"
"    }\n"
"}\n"
"\n"
"// mark: its w's low byte (gpu_mesh_vertex_voxel), a model's voxel, a realm's block's glow\n"
"void emit_vertex(uint v, int c, ivec3 p, int d, uint voxel, uint mark, int k, ivec2 sub, bool step, bool lowered,\n"
"    float top, float below, uint sky, uint block, uint face_bone)\n"
"{\n"
"    vec3 corner = corners[d * 4 + c];\n"
"    if (textured != 0) {\n"
"        uint bits = uint(corner.x > 0.5) | (uint(corner.y > 0.5) << 1) | (uint(corner.z > 0.5) << 2);\n"
"        uint uv_corner = 0u;\n"
"        for (uint j = 0u; j < 4u; j++) {\n"
"            if (face_corners[uint(d) * 4u + j] == bits) uv_corner = j;\n"
"        }\n"
"        uint base = (max(voxel >> 24, 1u) - 1u) * 24u + uint(d) * 4u;\n"
"        uint face_base = uint(d) * 4u;\n"
"        vec2 uv0 = whole_texture != 0 ? whole_uvs[face_base] : uvs[base];\n"
"        if (k == 1) {\n"
"            vertex_uvs[v + uint(c)] = whole_texture != 0 ? whole_uvs[face_base + uv_corner] : uvs[base + uv_corner];\n"
"        } else {\n"
"            vec2 uv1 = whole_texture != 0 ? whole_uvs[face_base + 1u] : uvs[base + 1u];\n"
"            vec2 uv3 = whole_texture != 0 ? whole_uvs[face_base + 3u] : uvs[base + 3u];\n"
"            vec2 ab = (vec2(sub) + vec2(corner[axis_a[d]], corner[axis_b[d]])) / float(k);\n"
"            vertex_uvs[v + uint(c)] = uv0 + ab.x * (uv3 - uv0) + ab.y * (uv1 - uv0);\n"
"        }\n"
"    }\n"
"    int s = int(corner[axis_a[d]]) | (int(corner[axis_b[d]]) << 1);\n"
"    if (k > 1) {\n"
"        corner[axis_a[d]] = (float(sub.x) + corner[axis_a[d]]) / float(k);\n"
"        corner[axis_b[d]] = (float(sub.y) + corner[axis_b[d]]) / float(k);\n"
"    }\n"
"    if (step) {\n"
"        corner.y = corner.y > 0.5 ? top : below;\n"
"    } else if (lowered) {\n"
"        corner.y *= top;\n"
"    }\n"
"    uint light = (sky >> (8 * s)) & 255u;\n"
"    float w = float(mark) + float(d) * 256.0 + float(light) * 2048.0 + float(s) * 524288.0;\n"
"    if (colored != 0) {\n"
"        vertices[v + uint(c)] = vec4(place.xyz + (vec3(p) + corner) * place.w, w);\n"
"        vertex_colors[v + uint(c)] = is_smooth != 0 ? palette[voxel] : corner_color(palette[voxel], p, d, s);\n"
"        if (skinned != 0) {\n"
"            vertex_lights[v + uint(c)] = corner_bones(p + ivec3(corner), face_bone);\n"
"        }\n"
"    } else {\n"
"        vertices[v + uint(c)] = vec4(vec3(p) + corner, w);\n"
"        vertex_lights[(v + uint(c)) * light_stride] = sky;\n"
"        if (light_stride == 2u) {\n"
"            vertex_lights[(v + uint(c)) * 2u + 1u] = block;\n"
"        }\n"
"    }\n"
"}\n"
"\n"
"// is a voxel's side drawn: it shows, or it's a step, a side hidden by the material's own lower (water hides water) shown\n"
"//  over it, from its top (below) up to this one's (build_grid.c build_textured_grid_steps)\n"
"bool side_drawn(ivec3 p, int d, bool shown, float top, out bool step, out float below) {\n"
"    step = false;\n"
"    below = 0.0;\n"
"    if (shown) {\n"
"        return true;\n"
"    }\n"
"    if (d == 2 || d == 3) {\n"
"        return false;\n"
"    }\n"
"    uint neighbour = voxel_at(p + directions[d]);\n"
"    if (!is_drawn(neighbour)) {\n"
"        return false;\n"
"    }\n"
"    uint neighbour_height = height_of(neighbour);\n"
"    below = neighbour_height != 0u ? float(neighbour_height) / 8.0 : 1.0;\n"
"    step = below < top;\n"
"    return step;\n"
"}\n"
"\n"
"// a side's faces along each of its edges, 1 but at a finer neighbour's border: its samples (tile) say which of them show\n"
"int side_span(ivec3 p, int d, out uint tile) {\n"
"    tile = 0u;\n"
"    if (wide != 0 && outside(p + directions[d])) {\n"
"        int size = 1 << depth;\n"
"        uint plane = voxels[4 + d];\n"      // voxel_grid_header's
"        if (plane != 0u) {\n"
"            int span = 1 << int(plane & 15u);\n"
"            tile = (cells_at + ((voxels[1] * cell_bits + 31u) >> 5)) * 4u + (plane >> 4) - 1u\n"
"                + uint((p[axis_a[d]] * size + p[axis_b[d]]) * span * span);\n"
"            if (border_sample(tile) != 0u) return span;\n"
"        }\n"
"    }\n"
"    return 1;\n"
"}\n"
"\n"
"void main() {\n"
"    // the draw its faces, once they all fit: one that didn't keeps its last faces and draw (its room grows, it's meshed again)\n"
"    if (stage == 2) {\n"
"        if (gl_GlobalInvocationID == uvec3(0u) && faces_wanted <= max_faces) {\n"
"            index_count = faces_wanted * 6u;\n"
"        }\n"
"        return;\n"
"    }\n"
"    if (stage != 0 && faces_wanted > max_faces) {\n"
"        return;\n"
"    }\n"
"    if (stage >= 3) {\n"
"        smooth_stage();\n"
"        return;\n"
"    }\n"
"    if (greedy == 1) {\n"
"        greedy_keys();\n"
"        return;\n"
"    }\n"
"    if (greedy == 2) {\n"
"        greedy_runs();\n"
"        return;\n"
"    }\n"
"    if (greedy == 3) {\n"
"        greedy_quads();\n"
"        return;\n"
"    }\n"
"    ivec3 p = ivec3(gl_GlobalInvocationID);\n"
"    if (outside(p)) {\n"
"        return;\n"
"    }\n"
"    uint voxel = voxel_at(p);\n"
"    if (!is_drawn(voxel)) {\n"
"        return;\n"
"    }\n"
"    // a lower block (flowing water): its top at its height, when its top shows\n"
"    uint height = height_of(voxel);\n"
"    bool shows[6];\n"
"    bool any_shows = false;\n"
"    for (int d = 0; d < 6; d++) {\n"
"        shows[d] = face_shows(p, d);\n"
"        any_shows = any_shows || shows[d];\n"
"    }\n"
"    if (!any_shows) return;\n"     // the cpu mesher builds no steps for a wholly hidden voxel either
"    bool lowered = height != 0u && shows[3];\n"
"    float top = height != 0u ? float(height) / 8.0 : 1.0;\n"
"    // counted in a loop of its own: the one that writes has no branch on the stage (doc/modules/rendering.md)\n"
"    if (stage == 0) {\n"
"        uint wanted = 0u;\n"
"        for (int d = 0; d < 6; d++) {\n"
"            bool step;\n"
"            float below;\n"
"            uint tile;\n"
"            if (!side_drawn(p, d, shows[d], top, step, below)) continue;\n"
"            int k = side_span(p, d, tile);\n"
"            for (int t = 0; t < k*k; t++) {\n"
"                if (k == 1 || border_sample(tile + uint(t)) == 2u) wanted++;\n"
"            }\n"
"        }\n"
"        atomicAdd(faces_wanted, wanted);\n"
"        return;\n"
"    }\n"
"    uint mark = wide != 0 ? (block_of(voxel) >> 8) & 255u : voxel;\n"
"    for (int d = 0; d < 6; d++) {\n"
"        bool step;\n"
"        float below;\n"
"        uint tile;\n"
"        if (!side_drawn(p, d, shows[d], top, step, below)) continue;\n"
"        uint face_light4 = lit != 0 ? face_lights(p, d) : 0xFFFFFFFFu;\n"
"        // blocks' light (glow stones, lamps), terrain's: none past the world\n"
"        uint face_block4 = lit != 0 && blocks_offset != 0u ? face_lights_in(p, d, blocks_offset, 0u, 0u) : 0u;\n""        // its bone (bone_parts_face): its voxel's, or the one in front if its part's air, else the first\n"
"        uint face_bone = 0u;\n"
"        if (skinned != 0) {\n"
"            face_bone = bone_at(p);\n"
"            face_bone = face_bone != 255u ? face_bone : bone_at(p + directions[d]);\n"
"            face_bone = face_bone != 255u ? face_bone : 0u;\n"
"        }\n"
"        int k = side_span(p, d, tile);\n"
"        for (int t = 0; t < k*k; t++) {\n"
"            if (k > 1 && border_sample(tile + uint(t)) != 2u) continue;\n"
"            ivec2 sub = ivec2(t/k, t%k);\n"
"            uint sky = k > 1 ? subface_lights(face_light4, sub, k) : face_light4;\n"
"            uint block = k > 1 ? subface_lights(face_block4, sub, k) : face_block4;\n"
"            uint face = atomicAdd(faces_written, 1u);\n"
"            uint v = face * 4u;\n"
"            emit_vertex(v, 0, p, d, voxel, mark, k, sub, step, lowered, top, below, sky, block, face_bone);\n"
"            emit_vertex(v, 1, p, d, voxel, mark, k, sub, step, lowered, top, below, sky, block, face_bone);\n"
"            emit_vertex(v, 2, p, d, voxel, mark, k, sub, step, lowered, top, below, sky, block, face_bone);\n"
"            emit_vertex(v, 3, p, d, voxel, mark, k, sub, step, lowered, top, below, sky, block, face_bone);\n"
"            uint i = face * 6u;\n"
"            indices[i] = v;\n"
"            indices[i + 1u] = v + 1u;\n"
"            indices[i + 2u] = v + 2u;\n"
"            indices[i + 3u] = v;\n"
"            indices[i + 4u] = v + 2u;\n"
"            indices[i + 5u] = v + 3u;\n"
"        }\n"
"    }\n"
"}\n";

// drawing a gpu mesh: colours from the model's palette, each direction a shade, lit by light_mode (gpu_mesh_light_*)
#define zox_gpu_mesh_colors_max 64
static const char* zox_gpu_mesh_vertex_source =
"layout(location = 0) in vec4 vertex;\n"
"layout(location = 1) in uint face_lights;\n"
"uniform mat4 camera_matrix;\n"
"uniform vec4 transform;\n"
"uniform vec4 colors[64];\n"
"out vec3 base;\n"
"out float vertex_light;\n"
"out vec2 side;\n"
"flat out vec4 corner_lights;\n"
"const float shades[6] = float[6](0.72, 0.86, 0.5, 1.0, 0.64, 0.92);\n"
"void main() {\n"
"    gl_Position = camera_matrix * vec4(transform.xyz + vertex.xyz * transform.w, 1.0);\n"
"    int w = int(vertex.w + 0.5);\n"
"    int direction = (w >> 8) & 7;\n"
"    int s = (w >> 19) & 3;\n"
"    base = colors[((w & 255) + 63) % 64].rgb * shades[direction];\n"
"    vertex_light = float((w >> 11) & 255) / 255.0;\n"
"    side = vec2(float(s & 1), float(s >> 1));\n"
"    corner_lights = vec4(float(face_lights & 255u), float((face_lights >> 8) & 255u),\n"
"        float((face_lights >> 16) & 255u), float(face_lights >> 24)) / 255.0;\n"
"}\n";
static const char* zox_gpu_mesh_fragment_source =
"in vec3 base;\n"
"in float vertex_light;\n"
"in vec2 side;\n"
"flat in vec4 corner_lights;\n"
"uniform int light_mode;\n"
"out vec4 frag_color;\n"
"void main() {\n"
"    float light = 1.0;\n"
"    if (light_mode == 1) {\n"
"        light = dot(corner_lights, vec4(0.25));\n"
"    } else if (light_mode == 2) {\n"
"        light = vertex_light;\n"
"    } else if (light_mode == 3) {\n"
"        light = mix(mix(corner_lights.x, corner_lights.y, side.x), mix(corner_lights.z, corner_lights.w, side.x), side.y);\n"
"    }\n"
"    frag_color = vec4(base * light, 1.0);\n"
"}\n";

// drawing a textured gpu chunk mesh, as textured3D draws a cpu one: the tilemap's texel times its light (its face's 4
//  corner lights blended across the face, no diagonal seam), its glow (its vertices': BlockGlow), brightness and fog
//  - transform: xyz unused, w a voxel's size; shading: x brightness, y its fade (zox_faded: MeshFade)
static const char* zox_gpu_mesh_textured_vertex_source =
"layout(location = 0) in vec4 vertex;\n"
"layout(location = 1) in uvec2 face_lighting;\n"  // its 4 corners' sky then blocks' light
"layout(location = 2) in vec2 vertex_uv;\n"
"layout(location = 3) in vec4 place;\n"         // a draw's own (chunk_gpu_render_meshes): its chunk's position, its scale
"layout(location = 4) in vec4 draw_shading;\n"  // a draw's own: its shading, its fade
"uniform mat4 camera_matrix;\n"
"out vec2 uv;\n"
"out vec2 side;\n"
"flat out vec4 corner_lights;\n"
"flat out vec4 corner_blocks;\n"
"flat out float glow;\n"
"flat out vec4 shading;\n"
"void main() {\n"
"    gl_Position = zox_eye(camera_matrix * vec4(place.xyz + vertex.xyz * place.w, 1.0));\n"
"    shading = draw_shading;\n"
"    uv = vertex_uv;\n"
"    glow = float(int(vertex.w + 0.5) & 255) / 255.0;\n"
"    int s = (int(vertex.w + 0.5) >> 19) & 3;\n"
"    side = vec2(float(s & 1), float(s >> 1));\n"
"    corner_lights = vec4(float(face_lighting.x & 255u), float((face_lighting.x >> 8) & 255u),\n"
"        float((face_lighting.x >> 16) & 255u), float(face_lighting.x >> 24)) / 255.0;\n"
"    corner_blocks = vec4(float(face_lighting.y & 255u), float((face_lighting.y >> 8) & 255u),\n"
"        float((face_lighting.y >> 16) & 255u), float(face_lighting.y >> 24)) / 255.0;\n"
"}\n";
static const char* zox_gpu_mesh_textured_fragment_source =
"flat in vec4 shading;\n"
"uniform sampler2D zexture;\n"
"in vec2 uv;\n"
"in vec2 side;\n"
"flat in vec4 corner_lights;\n"
"flat in vec4 corner_blocks;\n"
"flat in float glow;\n"
"out vec4 frag_color;\n"
"const float GLOW = 3.0;\n"     // as textured3D's: a glowing face lit fully, up to this much past white
"void main() {\n"
#ifdef zox_gpu_uv_debug
"    frag_color = vec4(uv, 0.0, 1.0);\n"
"    return;\n"
#endif
"    vec4 texel = texture(zexture, uv);\n"
"    if (texel.a <= 0.0 || zox_faded(shading.y)) {\n"
"        discard;\n"
"    }\n"
"    float light = mix(mix(corner_lights.x, corner_lights.y, side.x), mix(corner_lights.z, corner_lights.w, side.x), side.y);\n"
"    float block = mix(mix(corner_blocks.x, corner_blocks.y, side.x), mix(corner_blocks.z, corner_blocks.w, side.x), side.y);\n"
"    vec3 color = texel.rgb * (glow > 0.0 ? vec3(1.0) : zox_light(light, block)) * (1.0 + glow * GLOW) * shading.x;\n"
"    frag_color = vec4(zox_fog(color), texel.a);\n"
"}\n";

// a grid's bytes uploaded: (2^depth + 2)^3 rounded up to whole uints (depth 0's 27 is 28), grids are made that big
//  (every build: the grids are filled without compute too, web)
static inline size_t gpu_mesh_grid_bytes(byte depth) {
    const size_t length = octree_size(depth) + 2;
    return (length * length * length + 3) & ~(size_t) 3;
}

// greedy's scratch for a grid at depth: each face's key, bones and run (3 uints, 6 faces a voxel)
static inline size_t gpu_mesh_greedy_bytes(byte depth) {
    const size_t size = octree_size(depth);
    return 6 * size * size * size * 3 * sizeof(uint);
}

// a mesh's room for the faces its grid wants (read back, gpu_mesh_counted): a quarter more, so a few faces added (a
//  block placed, a voxel painted) fit without meshing it twice
static inline uint gpu_mesh_room(uint faces) {
    return faces + faces / 4;
}

// what a block is to the shader: its material (block_material_of), glow (0-255), a lower one's
//  height in eighths (0 full), if it stops light (block_solidity_of), and its tile (TilemapIndex, 0 none)
static inline uint gpu_mesh_block(byte material, byte glow, byte height, byte stops, byte tile) {
    return material | (glow << 8) | ((height & 15) << 16) | ((stops & 3) << 20) | ((uint) tile << 24);
}

#if (defined(zox_opengl) || defined(zox_vulkan)) && !defined(zox_disable_compute)

// the textured chunk draw program, 0 without compute
uint gpu_mesh_textured_program() {
    if (!zox_gpu_compute_supported()) {
        return 0;
    }
    // the camera's view block before each stage, as file shaders get it (res/shaders/view.glsl)
    char* vertex = shader_add_view(zox_gpu_mesh_textured_vertex_source, 0);
    char* fragment = shader_add_view(zox_gpu_mesh_textured_fragment_source, 1);
    const uint program = vertex && fragment ? zox_gpu_draw_program(vertex, fragment) : 0;
    free(vertex);
    free(fragment);
    return program;
}

// a mesher with room for max_faces faces, 1 on success (needs a compute capable context)
byte gpu_mesher_create(GpuMesher* mesher, uint max_faces) {
    memset(mesher, 0, sizeof(GpuMesher));
    if (!zox_gpu_compute_supported()) {
        return 0;
    }
    mesher->program = zox_gpu_compute_program(zox_gpu_mesh_source);
    if (!mesher->program) {
        return 0;
    }
    const uint zero = 0;
    mesher->max_faces = max_faces;
    mesher->edge_faces = 1;
    mesher->place = (float4) { 0, 0, 0, 1 };
    memset(mesher->drawn, 255, sizeof(mesher->drawn));
    memset(mesher->hides, 255, sizeof(mesher->hides));
    mesher->voxels = zox_gpu_storage_buffer(sizeof(uint), &zero);
    mesher->lights = zox_gpu_storage_buffer(sizeof(uint), &zero);
    mesher->command = zox_gpu_storage_buffer(sizeof(zox_gpu_mesh_command_reset), zox_gpu_mesh_command_reset);
    mesher->count = zox_gpu_storage_buffer_read(sizeof(zox_gpu_mesh_count_reset), zox_gpu_mesh_count_reset);
    mesher->vertices = zox_gpu_storage_buffer((size_t) max_faces * 4 * sizeof(float4), NULL);
    mesher->vertex_lights = zox_gpu_storage_buffer((size_t) max_faces * 4 * sizeof(uint), NULL);
    mesher->indices = zox_gpu_storage_buffer((size_t) max_faces * 6 * sizeof(uint), NULL);
    mesher->vertex_uvs = zox_gpu_storage_buffer((size_t) max_faces * 4 * sizeof(float2), NULL);
    mesher->vertex_colors = zox_gpu_storage_buffer((size_t) max_faces * 4 * sizeof(uint), NULL);
    return 1;
}

void gpu_mesher_dispose(GpuMesher* mesher) {
    if (mesher->program) {
        zox_gpu_dispose_program(mesher->program);
        zox_gpu_dispose_buffer(mesher->voxels);
        zox_gpu_dispose_buffer(mesher->lights);
        zox_gpu_dispose_buffer(mesher->command);
        zox_gpu_dispose_buffer(mesher->count);
        if (mesher->vao) {
            zox_gpu_dispose_vao(mesher->vao);
        }
        zox_gpu_dispose_buffer(mesher->vertices);
        zox_gpu_dispose_buffer(mesher->vertex_lights);
        zox_gpu_dispose_buffer(mesher->indices);
        zox_gpu_dispose_buffer(mesher->vertex_uvs);
        zox_gpu_dispose_buffer(mesher->vertex_colors);
        zox_gpu_dispose_buffer(mesher->scratch);
        zox_gpu_fence_dispose(mesher->fence);
    }
    memset(mesher, 0, sizeof(GpuMesher));
}


// room in the scratch buffer, grown in place
static void gpu_mesher_scratch(GpuMesher* mesher, size_t bytes) {
    if (!mesher->scratch) {
        mesher->scratch = zox_gpu_storage_buffer(bytes, NULL);
        mesher->scratch_bytes = bytes;
    } else if (mesher->scratch_bytes < bytes) {
        zox_gpu_storage_upload(mesher->scratch, bytes, NULL);
        mesher->scratch_bytes = bytes;
    }
    zox_gpu_storage_bind(10, mesher->scratch);
}

#define gpu_mesh_settle_steps 8     // each time, even: the last step's is the one read
#define gpu_mesh_settle_back 0.07f  // the pull back to the voxels' own corners: more keeps more of their steps, less wears thin arms
#define gpu_mesh_settle_words 14    // a corner's in the table (the shader's smooth_words)

// a stage of the shader's, groups of 64 of it
static inline void gpu_mesh_stage(const GpuMesher* mesher, int stage, uint groups) {
    zox_gpu_compute_uniform_int(mesher->program, "stage", stage);
    zox_gpu_compute_dispatch(groups, 1, 1);
}

// a smooth model's corners settled once its faces are written (the shader's smooth_stage): a table of them in scratch, twice as many
//  slots as its faces at least (a surface has about a corner a face)
static void gpu_mesh_settle(GpuMesher* mesher) {
    uint slots = 64;
    while (slots < mesher->max_faces * 2) {
        slots *= 2;
    }
    gpu_mesher_scratch(mesher, (size_t) slots * gpu_mesh_settle_words * sizeof(uint));
    zox_gpu_compute_uniform_uint(mesher->program, "smooth_slots", slots);
    const uint table = slots / 64, corners = (mesher->max_faces * 4 + 63) / 64;
    gpu_mesh_stage(mesher, 3, table);
    gpu_mesh_stage(mesher, 4, corners);
    gpu_mesh_stage(mesher, 5, table);
    const float slow = (1 - gpu_mesh_settle_back) * (1 - gpu_mesh_settle_back);
    for (byte again = 0; again < 2; again++) {
        float push = 1;
        for (int i = 0; i < gpu_mesh_settle_steps; i++) {
            zox_gpu_compute_uniform_int(mesher->program, "smooth_step", i);
            zox_gpu_program_float4(mesher->program, "smooth_settling", (float4) { push, gpu_mesh_settle_back, again, 0 });
            gpu_mesh_stage(mesher, 6, table);
            push = i ? 4 / (4 - slow * push) : 2 / (2 - slow);
        }
        if (!again) {
            gpu_mesh_stage(mesher, 8, table);
        }
    }
    gpu_mesh_stage(mesher, 7, corners);
}

// a model's mesh: the voxels of block material (materials: each voxel value's, 256) and what hides
//  their faces (block_material_hides)
static inline void gpu_mesher_set_material(GpuMesher* mesher, const byte* materials, byte material) {
    memset(mesher->drawn, 0, sizeof(mesher->drawn));
    memset(mesher->hides, 0, sizeof(mesher->hides));
    for (int v = 1; v < 256; v++) {
        const uint bit = 1u << ((v - 1) & 31);
        if (materials[v] == material) {
            mesher->drawn[(v - 1) >> 5] |= bit;
        }
        if (block_material_hides(materials[v], material)) {
            mesher->hides[(v - 1) >> 5] |= bit;
        }
    }
}

// colored (a vox model): voxel v's colour colors[v - 1] (as ColorRGBs), materials (vox_material_table, NULL all solid):
//  only solid voxels darken corners (vox_lookup_solid)
static inline void gpu_mesher_set_colors(GpuMesher* mesher, const color_rgb* colors, int count, const byte* glows,
    int glows_count, const byte* materials)
{
    memset(mesher->palette, 0, sizeof(mesher->palette));
    memset(mesher->occludes, 0, sizeof(mesher->occludes));
    for (int v = 1; v < 256 && v <= count; v++) {
        const color_rgb c = colors[v - 1];
        const uint glow = v <= glows_count ? glows[v - 1] : 0;
        mesher->palette[v] = c.r | (c.g << 8) | (c.b << 16) | (glow << 24);
    }
    for (int v = 1; v < 256; v++) {
        if (!materials || materials[v] == zox_block_material_solid) {
            mesher->occludes[(v - 1) >> 5] |= 1u << ((v - 1) & 31);
        }
    }
    mesher->colored = 1;
    mesher->ambient = zox_studio_light ? 2 : zox_ambient_occlusion;
}

// the cpu's face corners (voxel_face_vertices_n, blocks/dat/mesh.c), bit 0 x, 1 y, 2 z: a corner's uv is the
//  tilemap's at the cpu corner in the same place (uploaded once, made from the table on the first mesh)
uint zox_gpu_mesh_face_corners[24];
byte zox_gpu_mesh_face_corners_made = 0;

// a realm's mesh: the voxels of block material, uvs the tilemap's (TilemapUVs in a buffer: 24 float2 a look), what
//  hides their faces as cpu sides (block_material_hides), textured: each vertex its uv, 0 none
static inline void gpu_mesher_set_blocks(GpuMesher* mesher, uint uvs, byte material, byte textured) {
    if (!zox_gpu_mesh_face_corners_made) {
        for (byte i = 0; i < 24; i++) {
            const float3 c = voxel_face_vertices_n[i / 4][i % 4];
            zox_gpu_mesh_face_corners[i] = (c.x > 0.5f) | ((c.y > 0.5f) << 1) | ((c.z > 0.5f) << 2);
        }
        zox_gpu_mesh_face_corners_made = 1;
    }
    mesher->wide = 1;
    mesher->uvs = uvs;
    mesher->material = material;
    mesher->textured = textured;
    mesher->whole_texture = 0;
}

// a liquid's own texture: the same full-face uvs as the cpu mesher, not its block's tilemap tile
static inline void gpu_mesher_set_whole_texture(GpuMesher* mesher) {
    mesher->whole_texture = 1;
}

// meshes a chunk's grid at depth, the mesh stays on the gpu
//  - voxels: gpu_mesh_grid_bytes(depth) cells, x then y then z, a voxel of border from the neighbours (smooth_grid's
//      layout, padded), a byte each for a model's, a realm's (gpu_mesher_set_blocks) as packed (voxel_grid_pack)
//  - present: bit OCTREE_INDEX set for each nearby chunk that has voxels (the middle's), a missing one is air
//  - lights (the same layout), lights_present and lighting light it, NULL leaves it unlit (full light)
void gpu_mesh_grid(GpuMesher* mesher, const void* voxels, const byte* lights, byte depth, uint present, uint lights_present, const GpuMeshLighting* lighting) {
    // its draw (command) left as it was: written once its faces all fit (stage 2)
    zox_gpu_storage_write(mesher->count, 0, sizeof(zox_gpu_mesh_count_reset), zox_gpu_mesh_count_reset);
    const size_t cells = gpu_mesh_grid_bytes(depth);
    // whole new bytes (gl's glBufferData): writing into the buffer an earlier dispatch still reads made vulkan copy its
    //  old bytes to new memory first (~0.18ms a mesh, two 39KB grids), only to overwrite them
    const voxel_grid_header* packed = mesher->wide ? voxels : NULL;
    zox_gpu_storage_upload(mesher->voxels, packed ? packed->bytes : cells, voxels);
    const byte lit = lights && lighting;
    if (lit || (mesher->sided && lights)) {
        // or a model's sides (sided), and its bones after them (skinned)
        zox_gpu_storage_upload(mesher->lights, mesher->skinned || (lit && mesher->blocks) ? cells * 2 : cells, lights);
    }
    zox_gpu_compute_use(mesher->program);
    zox_gpu_compute_uniform_int(mesher->program, "depth", depth);
    zox_gpu_compute_uniform_uint(mesher->program, "max_faces", mesher->max_faces);
    zox_gpu_compute_uniform_int(mesher->program, "lit", lit);
    zox_gpu_compute_uniform_int(mesher->program, "edge_faces", mesher->edge_faces);
    zox_gpu_compute_uniform_uint(mesher->program, "present", present);
    zox_gpu_compute_uniform_uint(mesher->program, "lights_present", lights_present);
    zox_gpu_compute_uniform_uint(mesher->program, "light_stride", (uint) gpu_mesher_light_stride(mesher));
    zox_gpu_compute_uniform_uint(mesher->program, "blocks_offset", lit && mesher->blocks ? (uint) cells : 0);
    zox_gpu_compute_uniform_int(mesher->program, "wide", mesher->wide);
    zox_gpu_compute_uniform_uint(mesher->program, "cell_bits", packed ? packed->bits : 8);
    zox_gpu_compute_uniform_uint(mesher->program, "cells_at", packed ? voxel_grid_cells_at(packed) : 0);
    zox_gpu_compute_uniform_uint(mesher->program, "kinds", packed ? packed->kinds : 0);
    if (mesher->wide) {
        zox_gpu_compute_uniform_uint(mesher->program, "material", mesher->material);
    } else {
        zox_gpu_compute_uniform_uint_array(mesher->program, "drawn", mesher->drawn, 8);
        zox_gpu_compute_uniform_uint_array(mesher->program, "hides", mesher->hides, 8);
    }
    zox_gpu_compute_uniform_int(mesher->program, "textured", mesher->textured);
    zox_gpu_compute_uniform_int(mesher->program, "whole_texture", mesher->whole_texture);
    if (mesher->whole_texture) {
        zox_gpu_compute_uniform_float2_array(mesher->program, "whole_uvs", &voxel_face_uvs[0][0], 24);
    }
    zox_gpu_compute_uniform_int(mesher->program, "colored", mesher->colored);
    zox_gpu_compute_uniform_int(mesher->program, "sided", mesher->sided);
    zox_gpu_compute_uniform_int(mesher->program, "greedy", mesher->greedy ? 1 : 0);
    zox_gpu_compute_uniform_int(mesher->program, "is_smooth", mesher->smooth);
    zox_gpu_compute_uniform_int(mesher->program, "skinned", mesher->skinned);
    if (mesher->skinned) {
        zox_gpu_compute_uniform_uint(mesher->program, "bones_count", mesher->bones_count);
        zox_gpu_compute_uniform_uint_array(mesher->program, "parents", mesher->parents, 64);
    }
    if (mesher->colored) {
        zox_gpu_compute_uniform_uint_array(mesher->program, "palette", mesher->palette, 256);
        zox_gpu_compute_uniform_uint_array(mesher->program, "occludes", mesher->occludes, 8);
        zox_gpu_program_float4(mesher->program, "place", mesher->place);
        zox_gpu_compute_uniform_int(mesher->program, "ambient", mesher->ambient);
    }
    if (mesher->textured) {
        zox_gpu_compute_uniform_uint_array(mesher->program, "face_corners", zox_gpu_mesh_face_corners, 24);
    }
    if (lit) {
        zox_gpu_compute_uniform_uint(mesher->program, "darklight", lighting->darklight);
        zox_gpu_compute_uniform_uint(mesher->program, "sunlight", lighting->sunlight);
    }
    zox_gpu_storage_bind(0, mesher->voxels);
    zox_gpu_storage_bind(1, mesher->command);
    zox_gpu_storage_bind(8, mesher->count);
    zox_gpu_storage_bind(2, mesher->vertices);
    zox_gpu_storage_bind(3, mesher->indices);
    zox_gpu_storage_bind(4, mesher->lights);
    zox_gpu_storage_bind(5, mesher->vertex_lights);
    zox_gpu_storage_bind(6, mesher->uvs ? mesher->uvs : mesher->vertex_uvs);    // a model's: any buffer, unread
    zox_gpu_storage_bind(7, mesher->vertex_uvs);
    zox_gpu_storage_bind(9, mesher->vertex_colors ? mesher->vertex_colors : mesher->vertex_uvs);   // terrain's: unwritten
    const uint groups = (octree_size(depth) + zox_gpu_mesh_group_size - 1) / zox_gpu_mesh_group_size;
    // its faces counted, then written if they all fit, then its draw set (stage 2): one that doesn't fit keeps its
    //  last faces and draw, its count read back grows it (gpu_mesher_counted, gpu_mesher_grow)
    zox_gpu_compute_uniform_int(mesher->program, "stage", 0);
    if (mesher->greedy) {
        // each face's key (2 uints), then a bit a cell for each direction's slices
        gpu_mesher_scratch(mesher, gpu_mesh_greedy_bytes(depth));
        zox_gpu_compute_dispatch(groups, groups, groups);   // its faces' keys, a voxel an invocation
        zox_gpu_compute_uniform_int(mesher->program, "greedy", 2);
        zox_gpu_compute_dispatch(groups, groups, 2);        // each row's runs: a row x, a slice y, a direction z
        zox_gpu_compute_uniform_int(mesher->program, "greedy", 3);
        zox_gpu_compute_dispatch(groups, groups, 2);        // each row's quads, counted
        zox_gpu_compute_uniform_int(mesher->program, "stage", 1);
        zox_gpu_compute_dispatch(groups, groups, 2);        // and written
    } else {
        zox_gpu_storage_bind(10, mesher->scratch ? mesher->scratch : mesher->vertex_uvs);  // unread
        zox_gpu_compute_dispatch(groups, groups, groups);
        zox_gpu_compute_uniform_int(mesher->program, "stage", 1);
        zox_gpu_compute_dispatch(groups, groups, groups);
    }
    if (mesher->smooth) {
        gpu_mesh_settle(mesher);
    }
    zox_gpu_compute_uniform_int(mesher->program, "stage", 2);
    zox_gpu_compute_dispatch(1, 1, 1);
    zox_gpu_compute_use(0);
    zox_gpu_fence_dispose(mesher->fence);
    mesher->fence = zox_gpu_fence();
}

// meshes a voxel octree alone (no neighbours) at depth (its own, or lower for a lod), unlit, 1 on success
//  - blocks: what each value is in one meshed as a realm's (gpu_mesh_block), NULL a model's
byte gpu_mesh_VoxelNode(GpuMesher* mesher, const VoxelNode* voxels, const uint* blocks, byte depth) {
    const int length = octree_size(depth) + 2;
    const size_t cells = gpu_mesh_grid_bytes(depth), bytes = mesher->wide ? sizeof(ushort) : sizeof(byte);
    void* grid = calloc(cells, bytes);
    if (!grid) {
        return 0;
    }
    const int3 origin = { 1, 1, 1 };
    ChunkBlocks kinds = { 0 };
    if (mesher->wide) {
        chunk_voxels_fill((chunk_voxels) { (VoxelNode*) voxels }, depth, depth, origin, grid, length, &kinds);
    } else {
        octree_fill_grid(*voxels, 0, depth, int3_zero, origin, grid, length, 0);
    }
    GridVoxels packed = { 0 };
    if (mesher->wide) {
        voxel_grid_pack(&packed, grid, blocks, kinds.length, cells, &(voxel_borders) { 0 });
    }
    if (!mesher->wide || packed.value) {
        gpu_mesh_grid(mesher, mesher->wide ? packed.value : grid, NULL, depth, 1u << OCTREE_INDEX(0, 0, 0), 0, NULL);
    }
    free(grid);
    dispose_ChunkBlocks(&kinds);
    resize_GridVoxels(&packed, 0);
    return 1;
}

// the faces a mesh wanted and wrote, once the gpu's done with its last mesh (it never waits): 1 and faces set when read, its
//  fence disposed
//  - fence: its last mesh's (MeshFence, GpuMesher's), count: its count buffer (MeshCommandGPULink's y)
//  - each mesh's count reads once; over its room nothing was written, its last faces and draw kept: its room grows to
//    them (gpu_mesh_room) and it's meshed again
//  - faces: x those it wanted, y those written: as many if they fit its room, else a driver's fault (gpu_mesh_check_written)
byte gpu_mesh_counted(ulong* fence, uint count, guint2* faces) {
    if (!*fence || !count || !zox_gpu_fence_done(*fence)) {
        return 0;
    }
    zox_gpu_fence_dispose(*fence);
    *fence = 0;
    *faces = guint2_zero;
    zox_gpu_storage_read(count, 0, sizeof(guint2), faces);
    return 1;
}

// the faces the last mesh wanted (gpu_mesh_counted)
byte gpu_mesher_counted(GpuMesher* mesher, uint* faces) {
    guint2 counts = guint2_zero;
    const byte read = gpu_mesh_counted(&mesher->fence, mesher->count, &counts);
    if (read) {
        *faces = counts.x;
    }
    return read;
}

// room for faces and a quarter more if it has less, 1 when it grew: its mesh is gone, mesh it again
byte gpu_mesher_grow(GpuMesher* mesher, uint faces) {
    if (faces <= mesher->max_faces) {
        return 0;
    }
    mesher->max_faces = gpu_mesh_room(faces);
    zox_gpu_storage_upload(mesher->vertices, (size_t) mesher->max_faces * 4 * sizeof(float4), NULL);
    zox_gpu_storage_upload(mesher->vertex_lights, (size_t) mesher->max_faces * 4 * gpu_mesher_light_stride(mesher) * sizeof(uint), NULL);
    zox_gpu_storage_upload(mesher->indices, (size_t) mesher->max_faces * 6 * sizeof(uint), NULL);
    zox_gpu_storage_upload(mesher->vertex_uvs, (size_t) mesher->max_faces * 4 * sizeof(float2), NULL);
    if (mesher->vertex_colors) {
        zox_gpu_storage_upload(mesher->vertex_colors, (size_t) mesher->max_faces * 4 * sizeof(uint), NULL);
    }
    zox_gpu_storage_write(mesher->command, 0, sizeof(zox_gpu_mesh_command_reset), zox_gpu_mesh_command_reset);
    return 1;
}

// the faces the last mesh wrote (it waits for the gpu): all it wanted, none if they didn't fit max_faces
uint gpu_mesher_read_faces(GpuMesher* mesher) {
    uint faces = 0;
    zox_gpu_storage_read(mesher->count, 0, sizeof(uint), &faces);
    return faces <= mesher->max_faces ? faces : 0;
}

// the draw program for gpu meshes, 0 without compute (dispose with zox_gpu_dispose_program)
uint gpu_mesh_draw_program() {
    if (!zox_gpu_compute_supported()) {
        return 0;
    }
    return zox_gpu_draw_program(zox_gpu_mesh_vertex_source, zox_gpu_mesh_fragment_source);
}

// draws the mesher's last mesh straight from its gpu buffers (call in a 3D render pass)
//  - position: the mesh's corner in the world, scale: a voxel's size, colors: the voxels' (voxel 1 is colors[0])
//  - light_mode: gpu_mesh_light_* (none for an unlit mesh)
void gpu_mesher_draw(GpuMesher* mesher, uint program, float4x4 camera_matrix, float3 position, float scale, const color_rgb* colors, int colors_count, byte light_mode) {
    if (!mesher->program || !program) {
        return;
    }
    if (!mesher->vao) {
        mesher->vao = zox_gpu_storage_mesh_vao(mesher->vertices, mesher->indices, 0, mesher->vertex_lights, 1, 0, 2, 0);
    }
    float4 palette[zox_gpu_mesh_colors_max];
    for (int i = 0; i < zox_gpu_mesh_colors_max; i++) {
        const color_rgb c = colors_count ? colors[i % colors_count] : (color_rgb) { 200, 200, 200 };
        palette[i] = (float4) { c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, 1 };
    }
    zox_gpu_compute_use(program);
    zox_gpu_program_float4x4(program, "camera_matrix", camera_matrix);
    zox_gpu_program_float4(program, "transform", (float4) { position.x, position.y, position.z, scale });
    zox_gpu_program_float4_array(program, "colors", palette, zox_gpu_mesh_colors_max);
    zox_gpu_program_int(program, "light_mode", light_mode);
    zox_gpu_draw_indirect(mesher->vao, mesher->command, 0);
    zox_gpu_compute_use(0);
}

#else

uint gpu_mesh_textured_program() { return 0; }
uint gpu_mesh_draw_program() { return 0; }
void gpu_mesher_draw(GpuMesher* mesher, uint program, float4x4 camera_matrix, float3 position, float scale, const color_rgb* colors, int colors_count, byte light_mode) { }
byte gpu_mesher_create(GpuMesher* mesher, uint max_faces) {
    (void) max_faces;
    memset(mesher, 0, sizeof(GpuMesher));
    return 0;
}
void gpu_mesher_dispose(GpuMesher* mesher) { memset(mesher, 0, sizeof(GpuMesher)); }
static inline void gpu_mesher_set_material(GpuMesher* mesher, const byte* materials, byte material) { }
static inline void gpu_mesher_set_blocks(GpuMesher* mesher, uint uvs, byte material, byte textured) { }
static inline void gpu_mesher_set_whole_texture(GpuMesher* mesher) { }
static inline void gpu_mesher_set_colors(GpuMesher* mesher, const color_rgb* colors, int count, const byte* glows,
    int glows_count, const byte* materials) { }
void gpu_mesh_grid(GpuMesher* mesher, const void* voxels, const byte* lights, byte depth, uint present, uint lights_present, const GpuMeshLighting* lighting) { }
byte gpu_mesh_VoxelNode(GpuMesher* mesher, const VoxelNode* voxels, const uint* blocks, byte depth) { return 0; }
uint gpu_mesher_read_faces(GpuMesher* mesher) { return 0; }
byte gpu_mesh_counted(ulong* fence, uint count, guint2* faces) { return 0; }
byte gpu_mesher_counted(GpuMesher* mesher, uint* faces) { return 0; }
byte gpu_mesher_grow(GpuMesher* mesher, uint faces) { return 0; }

#endif
