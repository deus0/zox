// a model's voxels of a kind at a depth into a grid as big as the model: a coarser one's are its nodes' own values
static void marching_fill(MarchingGrid* g, VoxelNode node, byte depth, byte target, int3 position, const byte* kinds, byte kind) {
    const int span = 1 << (target - depth);
    const int3 from = { position.x * span, position.y * span, position.z * span };
    if (from.x >= g->size.x - 2 || from.y >= g->size.y - 2 || from.z >= g->size.z - 2) {
        return;
    }
    if (depth < target && octree_is_open(node)) {
        for (byte i = 0; i < octree_length; i++) {
            const byte3 at = octree_positions[i];
            marching_fill(g, octree_part(node, i), depth + 1, target, (int3) { position.x * 2 + at.x, position.y * 2 + at.y, position.z * 2 + at.z },
                kinds, kind);
        }
        return;
    }
    const byte value = octree_value(node);
    if (!value || kinds[value] != kind) {
        return;
    }
    const int ends = int_min(from.z + span, g->size.z - 2);
    for (int x = from.x; x < int_min(from.x + span, g->size.x - 2); x++) for (int y = from.y; y < int_min(from.y + span, g->size.y - 2); y++) {
        memset(&g->voxels[((size_t) (x + 1) * g->size.y + y + 1) * g->size.z + from.z + 1], value, ends - from.z);
    }
}

// how light a point is by the way it faces, with no light else: softer than its voxels' faces' (add_voxel_face_colors), a curve between them
static inline float marching_shade(float3 out) {
    return 0.6f + 0.4f * (out.x * out.x * (out.x > 0 ? 0.76f : 0.55f) + out.y * out.y * (out.y > 0 ? 1 : 0.33f) + out.z * out.z * (out.z > 0 ? 0.44f : 0.66f));
}

// a point between others of a value, facing as the nearest does
static int marching_point_add(MarchingSurface* s, int** like, float3 at, byte value, int near) {
    if (s->count == s->room) {
        s->room = s->room * 2;
        s->points = realloc(s->points, s->room * sizeof(MarchingPoint));
        *like = realloc(*like, s->room * sizeof(int));
    }
    (*like)[s->count] = (*like)[near];
    s->points[s->count] = (MarchingPoint) { .at = at, .axis = s->points[near].axis, .value = value };
    return s->count++;
}

// its triangles where colours meet cut half way between them, each part one colour: else they'd run into each other over a voxel, or a line
//  of them be a saw (an eye, a brow). Which of the points before each is like
static int* marching_cut_colours(MarchingSurface* s) {
    int* like = malloc(int_max(1, s->room) * sizeof(int));
    for (int i = 0; i < s->count; i++) {
        like[i] = i;
    }
    const int length = s->length;
    for (int i = 0; i < length; i += 3) {
        int t[3] = { s->triangles[i], s->triangles[i + 1], s->triangles[i + 2] };
        byte v[3] = { s->points[t[0]].value, s->points[t[1]].value, s->points[t[2]].value };
        if (v[0] == v[1] && v[1] == v[2]) {
            continue;
        }
        const float3 at[3] = { s->points[t[0]].at, s->points[t[1]].at, s->points[t[2]].at };
        int parts[6][3], count = 0;
        if (v[0] != v[1] && v[1] != v[2] && v[2] != v[0]) {
            const float3 middle = float3_scale(float3_add(float3_add(at[0], at[1]), at[2]), 1.0f / 3);
            for (byte j = 0; j < 3; j++) {
                const byte after = (j + 1) % 3, before = (j + 2) % 3;
                const int m = marching_point_add(s, &like, middle, v[j], t[j]);
                const int a = marching_point_add(s, &like, float3_lerp(at[j], at[after], 0.5f), v[j], t[j]);
                const int b = marching_point_add(s, &like, float3_lerp(at[j], at[before], 0.5f), v[j], t[j]);
                memcpy(parts[count++], (int[3]) { t[j], a, m }, sizeof(parts[0]));
                memcpy(parts[count++], (int[3]) { t[j], m, b }, sizeof(parts[0]));
            }
        } else {
            const byte odd = v[1] == v[2] ? 0 : v[0] == v[2] ? 1 : 2, a = (odd + 1) % 3, b = (odd + 2) % 3;
            const float3 to_a = float3_lerp(at[odd], at[a], 0.5f), to_b = float3_lerp(at[odd], at[b], 0.5f);
            const int odd_a = marching_point_add(s, &like, to_a, v[odd], t[odd]), odd_b = marching_point_add(s, &like, to_b, v[odd], t[odd]);
            const int of_a = marching_point_add(s, &like, to_a, v[a], t[a]), of_b = marching_point_add(s, &like, to_b, v[a], t[b]);
            memcpy(parts[count++], (int[3]) { t[odd], odd_a, odd_b }, sizeof(parts[0]));
            memcpy(parts[count++], (int[3]) { of_a, t[a], t[b] }, sizeof(parts[0]));
            memcpy(parts[count++], (int[3]) { of_a, t[b], of_b }, sizeof(parts[0]));
        }
        memcpy(&s->triangles[i], parts[0], sizeof(parts[0]));
        for (int j = 1; j < count; j++) {
            marching_triangle(s, parts[j][0], parts[j][1], parts[j][2]);
        }
    }
    return like;
}

static float3* create_marching_normals(const MarchingSurface* s) {
    float3* normals = calloc(int_max(1, s->count), sizeof(float3));
    for (int i = 0; i < s->length; i += 3) {
        const int* t = &s->triangles[i];
        const float3 a = s->points[t[0]].at, out = float3_cross(float3_sub(s->points[t[1]].at, a), float3_sub(s->points[t[2]].at, a));
        for (byte j = 0; j < 3; j++) {
            normals[t[j]] = float3_add(normals[t[j]], out);
        }
    }
    for (int i = 0; i < s->count; i++) {
        normals[i] = float3_length(normals[i]) > 0.0001f ? float3_normalize(normals[i]) : (float3) { 0, 1, 0 };
    }
    return normals;
}

// a model's marching mesh at a depth, in the same place and as big as its voxels' (build_vox_mesh_at_depth); 0 its voxels aren't there yet
byte build_marching_mesh(ecs* world, entity vox, byte depth, byte kind, MeshIndicies* indicies, MeshVertices* vertices, MeshColors* colors) {
    const ColorRGBs* palette = zox_get(vox, ColorRGBs);
    if (!palette->length) {
        return 0;
    }
    const ColorGlows* glows = zox_has(vox, ColorGlows) ? zox_get(vox, ColorGlows) : NULL;
    const byte node_depth = zox_getv(vox, NodeDepth), target = int_min(depth, node_depth), down = node_depth - target;
    const int3 size = zox_getv(vox, ChunkSize);
    const float scale = zox_getv(vox, BlockScale), voxel = scale * (1 << down);
    MarchingGrid g = { .size = { (size.x + (1 << down) - 1) / (1 << down) + 2, (size.y + (1 << down) - 1) / (1 << down) + 2, (size.z + (1 << down) - 1) / (1 << down) + 2 } };
    g.voxels = calloc((size_t) g.size.x * g.size.y * g.size.z, 1);
    byte kinds[256];
    vox_material_table(zox_has(vox, MaterialIDs) ? zox_get(vox, MaterialIDs) : NULL, kinds);
    spinlock* lock = zox_octree_lock(world, vox);
    zox_octree_read_begin(lock);
    marching_fill(&g, *zox_get(vox, VoxelNode), 0, target, int3_zero, kinds, kind);
    zox_octree_read_end(lock);
    MarchingSurface s = create_marching_surface(&g, marching_times);
    free(g.voxels);
    float3* normals = create_marching_normals(&s);
    const float3 corner = float3_scale(calculate_vox_bounds(size, scale), -1);
    int* like = marching_cut_colours(&s);
    resize_MeshIndicies(indicies, s.length);
    resize_MeshVertices(vertices, s.count);
    resize_MeshColors(colors, s.count);
    if (s.length) {
        memcpy(indicies->value, s.triangles, s.length * sizeof(int));
    }
    for (int i = 0; i < s.count; i++) {
        const float3 at = s.points[i].at;
        // the grid has a voxel of air round it, and its whole places are voxels' middles
        vertices->value[i] = float3_add(corner, float3_scale((float3) { at.x - 0.5f, at.y - 0.5f, at.z - 0.5f }, voxel));
        const int j = int_min(s.points[i].value - 1, palette->length - 1);
        color_rgb c = palette->value[j];
        if (!zox_studio_light) {
            color_rgb_multiply_float(&c, marching_shade(normals[like[i]]));
        }
        colors->value[i] = color_glow(c, glows && j < glows->length ? glows->value[j] : 0);
    }
    free(normals);
    free(like);
    dispose_marching_surface(&s);
    return 1;
}
