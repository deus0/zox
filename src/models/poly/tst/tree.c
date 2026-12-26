// manual test: tree_shape, a tree from a seed (models/poly/fun/tree.c)
//  - 60 seeds of every kind in three sizes, one far off its usual proportions: each stands on the ground, up to its height and
//    out to its crown, every piece closed and facing out; its mesh is its faces, each one colour
//  - the same seed is the same tree, another isn't
//  - run: bash bsh/tst.sh tree_shape
static byte zox_tst_tree_ready(ecs* world) {
    (void) world;
    return 1;
}

// edges without a face on their other side
static int zox_tst_tree_open(const tree_shape* tree) {
    static signed char edges[tree_points][tree_points];
    memset(edges, 0, sizeof(edges));
    for (int i = 0; i < tree->face_count; i++) {
        const int f[4] = { tree->faces[i].x, tree->faces[i].y, tree->faces[i].z, tree->faces[i].x };
        for (int k = 0; k < 3; k++) {
            edges[f[k]][f[k + 1]]++;
        }
    }
    int open = 0;
    for (int a = 0; a < tree->point_count; a++) {
        for (int b = 0; b < tree->point_count; b++) {
            open += edges[a][b] != edges[b][a] || edges[a][b] > 1;
        }
    }
    return open;
}

static float zox_tst_tree_volume(const tree_shape* tree, int from, int to) {
    float volume = 0;
    for (int i = from; i < to; i++) {
        volume += float3_dot(tree->points[tree->faces[i].x], float3_cross(tree->points[tree->faces[i].y], tree->points[tree->faces[i].z])) / 6;
    }
    return volume;
}

static void zox_tst_tree_check(ecs* world) {
    (void) world;
    int most = 0;
    double ms = 0;
    for (uint seed = 0; seed < 60; seed++) {
        tree_form form = tree_form_new(seed % tree_kinds, 2 + 5 * (seed / tree_kinds % 3));
        if (seed % 4 == 3) {
            form.crown *= 2;
            form.trunk *= 3;
            form.bare = 0.6f;
        }
        tree_shape tree, again, other;
        tree_generate(&tree, seed, form);
        tree_generate(&again, seed, form);
        tree_generate(&other, seed + 1, form);
        float low = 1e9f, high = -1e9f, wide = 0;
        for (int i = 0; i < tree.point_count; i++) {
            const float3 p = tree.points[i];
            low = fminf(low, p.y);
            high = fmaxf(high, p.y);
            wide = fmaxf(wide, sqrtf(p.x * p.x + p.z * p.z));
        }
        zox_tst_check(fabsf(low) < 1e-3f && fabsf(high - form.height) < 1e-3f && fabsf(wide - form.crown) < 1e-3f,
            "tree [%i] is from [%f] to [%f], [%f] wide, its form [%f] and [%f]", seed, low, high, wide, form.height, form.crown);
        zox_tst_check(!zox_tst_tree_open(&tree), "tree [%i] has [%i] open edges", seed, zox_tst_tree_open(&tree));
        const float bark = zox_tst_tree_volume(&tree, 0, tree.bark_faces), leaves = zox_tst_tree_volume(&tree, tree.bark_faces, tree.face_count);
        zox_tst_check(bark > 0 && leaves > 0, "tree [%i] faces in, its bark [%f] its leaves [%f]", seed, bark, leaves);
        zox_tst_check(tree.point_count <= tree_points && tree.face_count <= tree_faces, "tree [%i] has [%i] points [%i] faces", seed, tree.point_count, tree.face_count);
        const size_t size = tree.point_count * sizeof(float3);
        zox_tst_check(tree.point_count == again.point_count && !memcmp(tree.points, again.points, size), "tree [%i] isn't the same twice", seed);
        zox_tst_check(tree.point_count != other.point_count || memcmp(tree.points, other.points, size), "trees [%i] and the next are the same", seed);
        MeshVertices vertices = { 0 };
        MeshIndicies indices = { 0 };
        MeshColors colors = { 0 };
        const double from = get_time_ms();
        build_tree_mesh(&vertices, &indices, &colors, seed, form);
        ms += get_time_ms() - from;
        const int corners = tree.face_count * 3;
        int wrong = vertices.length != corners || indices.length != corners || colors.length != corners;
        for (int i = 0; i < corners && !wrong; i++) {
            wrong += (int) indices.value[i] >= vertices.length || memcmp(&colors.value[i], &colors.value[i / 3 * 3], sizeof(color));
        }
        zox_tst_check(!wrong, "tree [%i]'s mesh isn't its faces", seed);
        dispose_MeshVertices(&vertices);
        dispose_MeshIndicies(&indices);
        dispose_MeshColors(&colors);
        most = tree.face_count > most ? tree.face_count : most;
    }
    zox_log("[tst] [metric] tree_shape: at most [%i] triangles, [%.3f] ms a mesh", most, ms / 60);
}
