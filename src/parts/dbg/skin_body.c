// a body's skin read once as it's drawn (its mesh, its bones, its joints), then posed and looked over as often as wanted:
//  what tears, smears or shows through its clothes. No systems, no time: the same each run (joint_poses.c)
//  - posed: each joint turned, its bones placed from them, each vertex moved by its two bones as bone.vert moves it
//  - torn: a face with a side over twice its length, its ends' bones not joined (a joint's own stretch isn't one)
//  - cracked: a corner whose faces' vertices move apart, their bones joined
//  - skin: a voxel of the body's own colour in front where clothes should hide it, looked at from six sides: straight out from
//    it there's none (under a hem or up a sleeve isn't one)
//  - inside: the back of a face in front, a gap in the skin
//  - crossed: voxels of limbs inside each other, the pose's doing and not the cloth's, so it's told apart
//  - pieces: voxels no joined bone ties to the rest, of the body or of one cloth, whatever the pose
#define skin_sides 6
#define skin_stretched 2.0f
#define skin_crack 0.1f         // voxels
#define skin_picture 256        // pixels a side as it's looked over, two a voxel
#define skin_name_max 24

enum { skin_joint_none, skin_joint_hinge, skin_joint_ball };
enum { skin_draw_plain, skin_draw_marked, skin_draw_bones };

typedef struct {
    int torn, cracked, skin, inside, crossed;
    int by_cloth[256];      // the torn faces and voxels of each entry of the body, + 1 (0 the body's own)
    byte side;              // it's seen best from
} skin_found;

typedef struct {
    MeshIndicies indicies;
    MeshVertices vertices;
    MeshColors colors;
    BoneIndexes weights;
    int faces;
    int* face_cells;        // the voxel each is of
    int* corners;           // the vertices in order of their places, so those at one corner are together
    float3* posed;
    byte* marks;            // each face's: 1 torn
    byte* bones_grid;       // each voxel's bone, 255 air
    byte* covers;           // each cell in clothes' volume (a voxel: those that cover its part), entry + 1
    byte* cloths;           // each voxel's clothes it's of, entry + 1, 0 the body's own
    byte* seen;             // each voxel's: 1 skin, 2 inside, 4 and 8 those at rest
    byte* crossing;         // a posed voxel's bone + 1, a grid
    int length;             // voxels a side
    int insides;            // voxels in the air of a colour only inside its parts (skin_body_insides)
    float size;
    float3 bounds;
    int count;              // bones
    byte parents[256];
    float3 pivots[256];
    byte joints[256];
    float3 axes[256];
    float2 limits[256];
    float cones[256];
    char names[256][skin_name_max];
    float4 turns[256];      // the pose
    float4 rotations[256];
    float3 places[256];
    char cloth_names[256][skin_name_max];
} skin_body;

typedef struct { float depth; int face, cell; byte back; } skin_pixel;

static inline int skin_cell_at(const skin_body* b, float3 p) {
    const int x = (int) floorf((p.x + b->bounds.x) / b->size), y = (int) floorf((p.y + b->bounds.y) / b->size),
        z = (int) floorf((p.z + b->bounds.z) / b->size);
    return x < 0 || y < 0 || z < 0 || x >= b->length || y >= b->length || z >= b->length ? -1 : (x * b->length + y) * b->length + z;
}

static inline byte skin_joined(const skin_body* b, byte x, byte y) {
    return x == y || b->parents[x] == y || b->parents[y] == x;
}

static inline byte skin_main_bone(byte4 w) {
    return w.z > 127 ? w.y : w.x;
}

static byte skin_palette_has(const ColorRGBs* colors, color_rgb value, float shade) {
    for (int k = 0; k < colors->length; k++) {
        color_rgb its = colors->value[k];
        if (shade != 1) {
            color_rgb_multiply_float(&its, shade);
        }
        if (color_rgb_equals(its, value)) {
            return 1;
        }
    }
    return 0;
}

// an entry's name, its model's without the numbers after it (one of many builds': their first's)
static void skin_cloth_name(ecs* world, entity vox, char* name) {
    const entity first = strstr(zox_get_name(vox), "(null)") ? zox_get_child_by_id(world, zox_get_parent(world, vox), zox_id(ChunkSize)) : vox;
    const char* from = zox_get_name(zox_valid(first) ? first : vox);
    snprintf(name, skin_name_max, "%s", strncmp(from, "model_", 6) ? from : from + 6);
    char* end = strrchr(name, '_');
    if (end) {
        *end = 0;
    }
}

// clothes made round it (combine_fit): theirs are where their own voxels went, and they cover a part's rows they've any on
static void skin_body_fit(ecs* world, skin_body* b, entity vox, entity cloth, int j, const byte* its, const byte* flesh) {
    const byte depth = zox_getv(vox, NodeDepth), own_depth = zox_getv(cloth, NodeDepth);
    const int length = b->length, own = octree_size(own_depth);
    const ushort3 from = zox_get(vox, CombinePositions)->value[j];
    byte* covered = calloc(256 * length, 1);
    combine_fit_covers(world, vox, j, covered, length);
    for (int i = 0; i < length * length * length; i++) {
        const int3 at = { i / (length * length), (i / length) % length, i % length };
        const int3 p = { at.x - from.x, at.y - from.y, at.z - from.z };
        if (b->bones_grid[i] == 255) {
            continue;
        }
        const byte part = getv_BoneNode(zox_get(vox, BoneNode), depth, int3_to_byte3(at));
        const byte inside = p.x >= 0 && p.y >= 0 && p.z >= 0 && p.x < own && p.y < own && p.z < own;
        const byte value = getv_VoxelNode(zox_get(vox, VoxelNode), depth, int3_to_byte3(at));
        // (or in any cloth's colour where it covers: skin it dyed, chunks3's combine_skin_dye, or one's edge in the next one's)
        if ((its[value] && inside && getv_VoxelNode(zox_get(cloth, VoxelNode), own_depth, int3_to_byte3(p))) || (covered[part * length + at.y] && !flesh[value])) {
            b->cloths[i] = j + 1;
        }
        if (covered[part * length + at.y]) {
            b->covers[i] = j + 1;
        }
    }
    free(covered);
}

// whose each voxel is (its colour one of a cloth's there), and which clothes cover it (inside their volume, as placed)
static void skin_body_cloths(ecs* world, skin_body* b, entity vox) {
    const CombineList* list = zox_get(vox, CombineList);
    const CombineOver* over = zox_get(vox, CombineOver);
    const CombineParents* parents = zox_get(vox, CombineParents);
    const CombinePositions* positions = zox_get(vox, CombinePositions);
    const CombineDepths* depths = zox_get(vox, CombineDepths);
    const CombineHeights* heights = zox_get(vox, CombineHeights);
    const ColorRGBs* colors = zox_get(vox, ColorRGBs);
    const float shade = zox_has(vox, CombineShade) ? zox_getv(vox, CombineShade) : 1;
    const byte depth = zox_getv(vox, NodeDepth);
    const int length = b->length;
    byte flesh[256] = { 0 };
    if (over->length != list->length || depths->length != list->length || heights->length != list->length) {
        return;
    }
    for (int j = 0; j < list->length; j++) {
        const entity part = list->value[j];
        for (int c = 0; zox_valid(part) && !(over->value[j] & (combine_over | combine_worn)) && c < colors->length && c < 255; c++) {
            flesh[c + 1] |= skin_palette_has(zox_get(part, ColorRGBs), colors->value[c], shade);
        }
    }
    for (int j = 0; j < list->length; j++) {
        const entity cloth = list->value[j];
        if (!(over->value[j] & combine_over) || (over->value[j] & combine_hang) || !zox_valid(cloth) || !zox_has(cloth, VoxelNode)) {
            continue;
        }
        skin_cloth_name(world, cloth, b->cloth_names[j + 1]);
        byte its[256] = { 0 };
        for (int c = 0; c < colors->length && c < 255; c++) {
            its[c + 1] = skin_palette_has(zox_get(cloth, ColorRGBs), colors->value[c], over->value[j] & combine_worn ? 1 : shade);
        }
        if (over->value[j] & combine_fit) {
            skin_body_fit(world, b, vox, cloth, j, its, flesh);
            continue;
        }
        const byte own_depth = zox_getv(cloth, NodeDepth), at_depth = depths->value[j] < own_depth ? depths->value[j] : own_depth;
        const int3 own = get_vox_size_at_depth(zox_getv(cloth, ChunkSize), own_depth, at_depth);
        int3 placed = over->value[j] & combine_fitted ? own : combine_over_size(world, combine_over_part(list, over, parents, j), own);
        placed.y = heights->value[j] ? heights->value[j] : own.y;
        const ushort3 from = positions->value[j];
        for (int i = 0; i < length * length * length; i++) {
            const int3 at = { i / (length * length), (i / length) % length, i % length };
            const int3 p = { at.x - from.x, at.y - from.y, at.z - from.z };
            const byte inside = p.x >= 0 && p.y >= 0 && p.z >= 0 && p.x < placed.x && p.y < placed.y && p.z < placed.z;
            const byte solid = b->bones_grid[i] != 255;
            if (!solid && !inside) {
                continue;
            }
            const byte value = getv_VoxelNode(zox_get(vox, VoxelNode), depth, int3_to_byte3(at));
            if (solid && its[value] && (inside || (!flesh[value] && !b->cloths[i]))) {
                b->cloths[i] = j + 1;
            }
            if (!inside || !zox_has(cloth, MaskOctree)) {
                continue;
            }
            const byte3 in = { combine_across(p.x, own.x, placed.x), p.y * own.y / placed.y, combine_across(p.z, own.z, placed.z) };
            const byte part = getv_BoneNode(zox_get(vox, BoneNode), depth, int3_to_byte3(at));
            if ((!solid || (part && combine_part_covered(parents, j, part))) && getv_MaskOctree(zox_get(cloth, MaskOctree), at_depth, in)) {
                b->covers[i] = j + 1;
            }
        }
    }
}

// a bone's joint in words: its side, and what of a body it is by where it hangs
static void skin_bone_name(ecs* world, entity e, char* name) {
    const entity parent = zox_get_parent(world, e), above = zox_valid(parent) && zox_has(parent, Bone) ? zox_get_parent(world, parent) : 0;
    const byte arm = zox_has(e, ArmBone), under_thigh = zox_valid(parent) && zox_has(parent, ThighBone);
    const char* kind = zox_has(e, WornBone) ? "worn" : zox_has(e, HipsBone) ? "waist" : zox_has(e, HeadBone) ? "neck" :
        zox_has(e, ShoulderBone) ? "collarbone" : zox_has(e, FingerBone) ? "finger" : zox_has(e, HandBone) ? "wrist" :
        zox_has(e, ThighBone) ? "hip" : arm ? (zox_valid(parent) && zox_has(parent, ShoulderBone) ? "shoulder" : "elbow") :
        under_thigh ? "knee" : zox_valid(above) && zox_has(above, ThighBone) ? "ankle" : zox_valid(parent) && zox_has(parent, Bone) ? "part" : "chest";
    const float x = zox_getv(e, BonePosition).x;
    const byte middle = !strcmp(kind, "waist") || !strcmp(kind, "neck") || !strcmp(kind, "chest");
    snprintf(name, skin_name_max, "%s%s", middle ? "" : x < 0 ? "right " : "left ", kind);
}

// voxels in pieces that no joined bones tie to the biggest one: the body's, or one cloth's alone (its entry + 1), by bone in
//  found if it's given
static int skin_body_pieces(const skin_body* b, byte cloth, int* found) {
    const int length = b->length, count = length * length * length;
    const int steps[6] = { -length * length, length * length, -length, length, -1, 1 };
    int* pieces = calloc(count, sizeof(int));
    int* queue = malloc(count * sizeof(int));
    int solid = 0, most = 0, piece = 0, biggest = 0;
    for (int i = 0; i < count; i++) {
        if (b->bones_grid[i] == 255 || pieces[i] || (cloth && b->cloths[i] != cloth)) {
            continue;
        }
        int head = 0, tail = 0;
        pieces[i] = ++piece;
        queue[tail++] = i;
        while (head < tail) {
            const int at = queue[head++];
            const int3 p = { at / (length * length), (at / length) % length, at % length };
            const byte within[6] = { p.x > 0, p.x < length - 1, p.y > 0, p.y < length - 1, p.z > 0, p.z < length - 1 };
            for (byte d = 0; d < 6; d++) {
                const int j = at + steps[d];
                if (within[d] && !pieces[j] && b->bones_grid[j] != 255 && (!cloth || b->cloths[j] == cloth) &&
                    skin_joined(b, b->bones_grid[at], b->bones_grid[j])) {
                    pieces[j] = piece;
                    queue[tail++] = j;
                }
            }
        }
        solid += tail;
        biggest = tail > most ? piece : biggest;
        most = int_max(most, tail);
    }
    for (int i = 0; i < count && found; i++) {
        found[b->bones_grid[i]] += pieces[i] && pieces[i] != biggest;
    }
    free(queue);
    free(pieces);
    return solid - most;
}

typedef struct { unsigned long long key; int vertex; } skin_corner;

static int skin_corner_compare(const void* x, const void* y) {
    const unsigned long long a = ((const skin_corner*) x)->key, b = ((const skin_corner*) y)->key;
    return a < b ? -1 : a > b;
}

static void skin_body_corners(skin_body* b) {
    const int count = b->vertices.length;
    skin_corner* order = malloc(sizeof(skin_corner) * int_max(1, count));
    for (int i = 0; i < count; i++) {
        const float3 p = float3_scale(float3_add(b->vertices.value[i], b->bounds), 2 / b->size);
        order[i] = (skin_corner) { ((unsigned long long) (lroundf(p.x) + 4) << 40) | ((unsigned long long) (lroundf(p.y) + 4) << 20) |
            (unsigned long long) (lroundf(p.z) + 4), i };
    }
    qsort(order, count, sizeof(skin_corner), skin_corner_compare);
    b->corners = malloc(sizeof(int) * int_max(1, count));
    for (int i = 0; i < count; i++) {
        b->corners[i] = i && order[i].key == order[i - 1].key ? -order[i].vertex - 1 : order[i].vertex;     // (below 0: the corner before's)
    }
    free(order);
}

// a body's voxels out in the air of a colour its parts have only inside them: bone where flesh was cut
static int skin_body_insides(ecs* world, const skin_body* b, entity vox) {
    const CombineList* list = zox_get(vox, CombineList);
    const CombineOver* over = zox_get(vox, CombineOver);
    const ColorRGBs* colors = zox_get(vox, ColorRGBs);
    const float shade = zox_has(vox, CombineShade) ? zox_getv(vox, CombineShade) : 1;
    byte in[256] = { 0 }, out[256] = { 0 };
    for (int j = 0; j < list->length && over->length == list->length; j++) {
        const entity part = list->value[j];
        if (!zox_valid(part) || !zox_has(part, VoxelNode)) {
            continue;
        }
        const byte depth = zox_getv(part, NodeDepth);
        const int size = octree_size(depth);
        byte seen[256] = { 0 };
        for (int i = 0; i < size * size * size; i++) {
            const int3 p = { i / (size * size), (i / size) % size, i % size };
            const byte value = getv_VoxelNode(zox_get(part, VoxelNode), depth, int3_to_byte3(p));
            for (byte d = 0; d < 6 && value && !seen[value]; d++) {
                const int3 q = int3_add(p, get_direction_int3(d));
                seen[value] = q.x < 0 || q.y < 0 || q.z < 0 || q.x >= size || q.y >= size || q.z >= size ||
                    !getv_VoxelNode(zox_get(part, VoxelNode), depth, int3_to_byte3(q));
            }
        }
        const ColorRGBs* its = zox_get(part, ColorRGBs);
        for (int k = 0; k < its->length && k < 255; k++) {
            color_rgb colour = its->value[k];
            if (shade != 1 && !(over->value[j] & combine_worn)) {
                color_rgb_multiply_float(&colour, shade);
            }
            for (int c = 0; c < colors->length && c < 255; c++) {
                if (color_rgb_equals(colour, colors->value[c])) {
                    in[c + 1] |= !seen[k + 1];
                    out[c + 1] |= seen[k + 1];
                }
            }
        }
    }
    const int length = b->length;
    const byte depth = zox_getv(vox, NodeDepth);
    int count = 0;
    for (int i = 0; i < length * length * length; i++) {
        const int3 p = { i / (length * length), (i / length) % length, i % length };
        const byte value = b->bones_grid[i] == 255 ? 0 : getv_VoxelNode(zox_get(vox, VoxelNode), depth, int3_to_byte3(p));
        for (byte d = 0; d < 6 && in[value] && !out[value]; d++) {
            const int3 q = int3_add(p, get_direction_int3(d));
            if (q.x < 0 || q.y < 0 || q.z < 0 || q.x >= length || q.y >= length || q.z >= length ||
                b->bones_grid[(q.x * length + q.y) * length + q.z] == 255) {
                count++;
                break;
            }
        }
    }
    return count;
}

// a body's as it's drawn, 0 with no mesh yet; skin_body_free it after
byte skin_body_read(ecs* world, entity skeleton, skin_body* b) {
    memset(b, 0, sizeof(*b));
    const entity mesh = zox_get_link(world, skeleton, ActiveMesh), vox = get_skeleton_vox(world, skeleton);
    if (!zox_valid(mesh) || !zox_has(mesh, BoneIndexes) || !zox_valid(vox) || !zox_has(vox, BoneNode)) {
        return 0;
    }
    if (zox_has(mesh, GpuMesh)) {
        if (!mesh3_read_gpu(world, mesh, &b->indicies, &b->vertices, &b->colors)) {
            return 0;
        }
        resize_BoneIndexes(&b->weights, b->vertices.length);
        zox_gpu_storage_read(zox_getv(mesh, BoneIndexGPULink), 0, sizeof(byte4) * b->vertices.length, b->weights.value);
    } else {
        clone_MeshIndicies(&b->indicies, zox_get(mesh, MeshIndicies));
        clone_MeshVertices(&b->vertices, zox_get(mesh, MeshVertices));
        clone_MeshColors(&b->colors, zox_get(mesh, MeshColors));
        clone_BoneIndexes(&b->weights, zox_get(mesh, BoneIndexes));
    }
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    b->count = int_min(bones->length, 255);
    memset(b->parents, 255, sizeof(b->parents));
    bone_parents_fill(world, bones, b->parents);
    for (int k = 0; k < b->count; k++) {
        const entity e = bones->value[k];
        b->pivots[k] = zox_getv(e, BonePosition);
        b->joints[k] = zox_has(e, JointHinge) ? skin_joint_hinge : zox_has(e, JointBall) ? skin_joint_ball : skin_joint_none;
        if (b->joints[k]) {
            b->axes[k] = zox_getv(e, JointAxis);
            b->limits[k] = zox_getv(e, JointLimits);
            b->cones[k] = zox_getv(e, JointCone);
        }
        skin_bone_name(world, e, b->names[k]);
        b->turns[k] = quaternion_identity;
    }
    const byte depth = zox_getv(vox, NodeDepth);
    b->length = octree_size(depth);
    b->size = zox_getv(vox, BlockScale);
    b->bounds = calculate_vox_bounds(zox_getv(vox, ChunkSize), b->size);
    const int count = b->length * b->length * b->length;
    b->bones_grid = malloc(count);
    b->covers = calloc(count, 1);
    b->cloths = calloc(count, 1);
    b->seen = calloc(count, 1);
    b->crossing = malloc(skin_picture * skin_picture * skin_picture / 8);
    bone_parts_fill(b->bones_grid, b->length, zox_get(vox, CombineBones), *zox_get(vox, BoneNode), 0, depth, int3_zero);
    skin_body_cloths(world, b, vox);
    b->insides = skin_body_insides(world, b, vox);
    skin_body_corners(b);
    b->faces = b->vertices.length / 4;
    b->posed = malloc(sizeof(float3) * int_max(1, b->vertices.length));
    b->marks = calloc(int_max(1, b->faces), 1);
    b->face_cells = malloc(sizeof(int) * int_max(1, b->faces));
    for (int f = 0; f < b->faces; f++) {
        const int* face = &b->indicies.value[f * 6];
        const float3* v = b->vertices.value;
        const float3 normal = float3_normalize(float3_cross(float3_sub(v[face[1]], v[face[0]]), float3_sub(v[face[2]], v[face[0]])));
        const float3 middle = float3_scale(float3_add(float3_add(v[face[0]], v[face[1]]), v[face[2]]), 1 / 3.0f);
        b->face_cells[f] = skin_cell_at(b, float3_sub(middle, float3_scale(normal, b->size * 0.5f)));
    }
    return 1;
}

void skin_body_free(skin_body* b) {
    dispose_MeshIndicies(&b->indicies);
    dispose_MeshVertices(&b->vertices);
    dispose_MeshColors(&b->colors);
    dispose_BoneIndexes(&b->weights);
    free(b->face_cells);
    free(b->corners);
    free(b->posed);
    free(b->marks);
    free(b->bones_grid);
    free(b->covers);
    free(b->cloths);
    free(b->seen);
    free(b->crossing);
    memset(b, 0, sizeof(*b));
}

// a bone's place and turn, its parent's first
static void skin_bone_place(skin_body* b, byte* placed, byte k) {
    if (placed[k]) {
        return;
    }
    placed[k] = 1;
    const byte parent = b->parents[k];
    if (parent >= b->count || parent == k) {
        b->places[k] = b->pivots[k];
        b->rotations[k] = b->turns[k];
        return;
    }
    skin_bone_place(b, placed, parent);
    b->places[k] = float3_add(b->places[parent], float4_rotate_float3(b->rotations[parent], float3_sub(b->pivots[k], b->pivots[parent])));
    b->rotations[k] = quaternion_rotate(b->rotations[parent], b->turns[k]);
}

static inline float3 skin_bone_move(const skin_body* b, byte bone, float3 p) {
    const byte k = bone < b->count ? bone : 0;
    return float3_add(b->places[k], float4_rotate_float3(b->rotations[k], float3_sub(p, b->pivots[k])));
}

// a triangle into a side's picture: across, up and away its corners there, rest its corners at rest
static void skin_triangle(const skin_body* b, skin_pixel* picture, int pixels, int face, const float3* at, const float3* rest) {
    const float area = (at[1].x - at[0].x) * (at[2].y - at[0].y) - (at[1].y - at[0].y) * (at[2].x - at[0].x);
    if (fabsf(area) < 0.0001f) {
        return;
    }
    const float3 inwards = float3_scale(float3_normalize(float3_cross(float3_sub(rest[1], rest[0]), float3_sub(rest[2], rest[0]))), -b->size * 0.5f);
    const int x0 = int_max(0, (int) floorf(float_min(at[0].x, float_min(at[1].x, at[2].x))));
    const int x1 = int_min(pixels - 1, (int) ceilf(float_max(at[0].x, float_max(at[1].x, at[2].x))));
    const int y0 = int_max(0, (int) floorf(float_min(at[0].y, float_min(at[1].y, at[2].y))));
    const int y1 = int_min(pixels - 1, (int) ceilf(float_max(at[0].y, float_max(at[1].y, at[2].y))));
    for (int x = x0; x <= x1; x++)
    for (int y = y0; y <= y1; y++) {
        const float px = x + 0.5f - at[0].x, py = y + 0.5f - at[0].y;
        const float u = (px * (at[2].y - at[0].y) - py * (at[2].x - at[0].x)) / area;
        const float v = ((at[1].x - at[0].x) * py - (at[1].y - at[0].y) * px) / area;
        const float away = at[0].z + u * (at[1].z - at[0].z) + v * (at[2].z - at[0].z);
        skin_pixel* pixel = &picture[x * pixels + y];
        if (u < 0 || v < 0 || u + v > 1 || (pixel->face && pixel->depth <= away)) {
            continue;
        }
        // (a hair in from its edges, or a pixel on one is of the cell past it)
        const float in_u = u + (1 / 3.0f - u) * 0.01f, in_v = v + (1 / 3.0f - v) * 0.01f;
        const float3 on = float3_add(rest[0], float3_add(float3_scale(float3_sub(rest[1], rest[0]), in_u), float3_scale(float3_sub(rest[2], rest[0]), in_v)));
        *pixel = (skin_pixel) { away, face + 1, skin_cell_at(b, float3_add(on, inwards)), area < 0 };
    }
}

// the posed body looked at from a side (its front, back, left, right, top, bottom), scale pixels a voxel, free it after
static skin_pixel* skin_body_look(const skin_body* b, byte side, int pixels, float scale) {
    skin_pixel* picture = calloc((size_t) pixels * pixels, sizeof(skin_pixel));
    static const byte axes[skin_sides] = { 2, 2, 0, 0, 1, 1 };
    const float way = side & 1 ? -1 : 1, pixel = scale / b->size;
    for (int i = 0; i < b->faces * 6; i += 3) {
        float3 at[3], rest[3];
        for (byte k = 0; k < 3; k++) {
            const float3 p = b->posed[b->indicies.value[i + k]];
            rest[k] = b->vertices.value[b->indicies.value[i + k]];
            // (turned so a face looked at from outside is wound the same from every side)
            const float across = axes[side] == 2 ? p.x * way : axes[side] == 0 ? -p.z * way : p.x;
            const float up = axes[side] == 1 ? -p.z * way : p.y, away = axes[side] == 2 ? p.z : axes[side] == 0 ? p.x : p.y;
            at[k] = (float3) { across * pixel + pixels * 0.5f, up * pixel + pixels * 0.5f, -away * way };
        }
        skin_triangle(b, picture, pixels, i / 6, at, rest);
    }
    return picture;
}

// corners whose vertices, their bones joined, are no longer in one place
static int skin_body_cracks(const skin_body* b) {
    int cracks = 0, first = 0;
    byte cracked = 0;
    for (int i = 0; i < b->vertices.length; i++) {
        if (b->corners[i] >= 0) {
            first = b->corners[i];
            cracked = 0;
            continue;
        }
        const int other = -b->corners[i] - 1;
        if (!cracked && skin_joined(b, skin_main_bone(b->weights.value[first]), skin_main_bone(b->weights.value[other])) &&
            float3_length(float3_sub(b->posed[first], b->posed[other])) > skin_crack * b->size) {
            cracks++;
            cracked = 1;
        }
    }
    return cracks;
}

// nothing of the clothes covering a voxel is straight out from a face of its (one up or down is at their open ends)
static byte skin_bared(const skin_body* b, int cell, int face) {
    const int* f = &b->indicies.value[face * 6];
    const float3* v = b->vertices.value;
    const float3 n = float3_normalize(float3_cross(float3_sub(v[f[1]], v[f[0]]), float3_sub(v[f[2]], v[f[0]])));
    if (fabsf(n.y) > 0.5f) {
        return 0;
    }
    const int dx = (int) lroundf(n.x), dz = (int) lroundf(n.z), length = b->length;
    int x = cell / (length * length), z = cell % length;
    const int y = cell / length % length;
    for (x += dx, z += dz; x >= 0 && z >= 0 && x < length && z < length; x += dx, z += dz) {
        const int at = (x * length + y) * length + z;
        if (b->cloths[at]) {
            return 0;
        }
        if (!b->covers[at]) {
            break;
        }
    }
    return 1;
}

// the pose in turns: what's wrong with it past what is at rest (rest: kept as that)
void skin_body_pose(skin_body* b, skin_found* found, byte rest) {
    memset(found, 0, sizeof(*found));
    byte placed[256] = { 0 };
    for (int k = 0; k < b->count; k++) {
        skin_bone_place(b, placed, k);
    }
    for (int i = 0; i < b->vertices.length; i++) {
        const byte4 w = b->weights.value[i];
        const float t = w.z / 255.0f;
        const float3 v = b->vertices.value[i], p = skin_bone_move(b, w.x, v);
        b->posed[i] = w.z ? float3_add(float3_scale(p, 1 - t), float3_scale(skin_bone_move(b, w.y, v), t)) : p;
    }
    for (int f = 0; f < b->faces; f++) {
        const int* face = &b->indicies.value[f * 6];
        byte torn = 0;
        for (byte j = 0; j < 6 && !torn; j++) {
            const int v = face[j], u = face[j / 3 * 3 + (j + 1) % 3];
            torn = !skin_joined(b, skin_main_bone(b->weights.value[v]), skin_main_bone(b->weights.value[u])) &&
                float3_length(float3_sub(b->posed[v], b->posed[u])) >
                skin_stretched * float3_length(float3_sub(b->vertices.value[v], b->vertices.value[u]));
        }
        b->marks[f] = torn;
        if (torn) {
            found->torn++;
            found->by_cloth[b->face_cells[f] < 0 ? 0 : b->cloths[b->face_cells[f]]]++;
        }
    }
    found->cracked = skin_body_cracks(b);
    const int count = b->length * b->length * b->length;
    for (int i = 0; i < count; i++) {
        b->seen[i] &= rest ? 0 : 12;
    }
    int most = -1;
    for (byte side = 0; side < skin_sides; side++) {
        skin_pixel* picture = skin_body_look(b, side, skin_picture, 2);
        int here = 0;
        for (int i = 0; i < skin_picture * skin_picture; i++) {
            const int cell = picture[i].cell;
            if (!picture[i].face) {
                continue;
            }
            here += b->marks[picture[i].face - 1];
            // (a gap a voxel wide at least: a slit between two merged faces is a pixel)
            const byte gap = picture[i].back && i / skin_picture && i % skin_picture && picture[i - 1].back && picture[i - skin_picture].back &&
                picture[i - skin_picture - 1].back;
            const byte kind = cell < 0 || (picture[i].back && !gap) ? 0 : gap ? 2 :
                b->covers[cell] && !b->cloths[cell] && skin_bared(b, cell, picture[i].face - 1) ? 1 : 0;
            if (!kind || (b->seen[cell] & (kind | kind << 2))) {
                continue;
            }
            here += 4;
            b->seen[cell] |= rest ? kind << 2 : kind;
            *(kind == 1 ? &found->skin : &found->inside) += 1;
            found->by_cloth[b->covers[cell] ? b->covers[cell] : b->cloths[cell]]++;
        }
        if (here > most) {
            most = here;
            found->side = side;
        }
        free(picture);
    }
    // limbs inside each other: each voxel where its bone takes it
    const int side = skin_picture / 2;
    memset(b->crossing, 0, side * side * side);
    for (int i = 0; i < count; i++) {
        const byte bone = b->bones_grid[i];
        if (bone == 255) {
            continue;
        }
        const float3 at = float3_sub((float3) { (i / (b->length * b->length) + 0.5f) * b->size, ((i / b->length) % b->length + 0.5f) * b->size,
            (i % b->length + 0.5f) * b->size }, b->bounds);
        const float3 p = float3_scale(skin_bone_move(b, bone, at), 1 / b->size);
        const int x = (int) floorf(p.x) + side / 2, y = (int) floorf(p.y) + side / 2, z = (int) floorf(p.z) + side / 2;
        if (x < 0 || y < 0 || z < 0 || x >= side || y >= side || z >= side) {
            continue;
        }
        byte* cell = &b->crossing[(x * side + y) * side + z];
        found->crossed += *cell && !skin_joined(b, *cell - 1, bone);
        *cell = bone + 1;
    }
}

static inline int skin_found_count(const skin_found* found) {
    return found->torn + found->cracked + found->skin + found->inside;
}

// what's wrong in words, and whose it is, "nothing wrong" with none
void skin_found_words(const skin_body* b, const skin_found* found, char* words, int size) {
    int left[256], at = 0;
    const int counts[4] = { found->torn, found->cracked, found->skin, found->inside };
    const char* named[4] = { "faces torn", "corners cracked", "voxels of skin seen", "voxels seen into" };
    words[0] = 0;
    for (byte k = 0; k < 4; k++) {
        if (counts[k] && at < size) {
            at += snprintf(words + at, size - at, "%s%i %s", at ? ", " : "", counts[k], named[k]);
        }
    }
    memcpy(left, found->by_cloth, sizeof(left));
    for (byte n = 0; at && n < 3 && at < size; n++) {
        int best = 0;
        for (int j = 1; j < 256; j++) {
            best = left[j] > left[best] ? j : best;
        }
        if (left[best]) {
            at += snprintf(words + at, size - at, "%s%s %i", n ? ", " : " by ", best ? b->cloth_names[best] : "skin", left[best]);
        }
        left[best] = 0;
    }
    if (!at) {
        snprintf(words, size, "nothing wrong");
    }
}

// a bone's paint as bone.vert's bone_paint
static color_rgb skin_bone_paint(byte bone) {
    float hue = bone * 0.618034f, rgb[3];
    hue -= floorf(hue);
    static const float phases[3] = { 0, 2 / 3.0f, 1 / 3.0f };
    for (byte i = 0; i < 3; i++) {
        const float at = hue + phases[i];
        rgb[i] = clampf(fabsf((at - floorf(at)) * 6 - 3) - 1, 0, 1) * 0.8f + 0.2f;
    }
    return (color_rgb) { rgb[0] * 255, rgb[1] * 255, rgb[2] * 255 };
}

// the pose as it is, from a side, into rgb at a column of pixels wide ones: plain, painted by its faces' bones, or marked
//  (torn magenta, skin seen red, seen into cyan)
void skin_body_draw(const skin_body* b, byte side, byte look, byte* rgb, int2 size, int column, int pixels) {
    skin_pixel* picture = skin_body_look(b, side, pixels, pixels / 84.0f);
    const byte marked = look == skin_draw_marked;
    for (int x = 0; x < pixels; x++)
    for (int y = 0; y < pixels; y++) {
        const skin_pixel* p = &picture[x * pixels + y];
        color_rgb value = { 118, 126, 136 };
        if (p->face) {
            const int* face = &b->indicies.value[(p->face - 1) * 6];
            const float3 n = float3_normalize(float3_cross(float3_sub(b->posed[face[1]], b->posed[face[0]]), float3_sub(b->posed[face[2]], b->posed[face[0]])));
            const float lit = 0.62f + 0.24f * fabsf(n.y) + 0.14f * fabsf(n.z);
            const color c = b->colors.value[face[0]];
            const color_rgb own = look == skin_draw_bones ? skin_bone_paint(p->cell < 0 ? 0 : b->bones_grid[p->cell]) : (color_rgb) { c.r, c.g, c.b };
            const byte seen = p->cell < 0 ? 0 : b->seen[p->cell];
            value = marked && b->marks[p->face - 1] ? (color_rgb) { 255, 0, 255 } : marked && p->back ? (color_rgb) { 0, 255, 255 } :
                marked && (seen & 5) ? (color_rgb) { 255, 0, 0 } : (color_rgb) { own.r * lit, own.g * lit, own.b * lit };
        }
        byte* to = &rgb[((size_t) (pixels - 1 - y) * size.x + column * pixels + x) * 3];
        to[0] = value.r;
        to[1] = value.g;
        to[2] = value.b;
    }
    free(picture);
}
