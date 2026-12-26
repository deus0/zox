// A tree from a seed: a tapered trunk that leans and bows, a few branches, and leaves, all closed low poly pieces pushed into
//  each other. It stands on its foot's middle: up to its form's height, no wider than its crown
//  - a fir's leaves are tiers of cones, a broad one's a ball on its trunk and on each branch, a tall one's one long ball
//  - the same seed and form are the same tree
#define tree_fir 0
#define tree_broad 1
#define tree_tall 2
#define tree_kinds 3
#define tree_trunk_rings 5
#define tree_trunk_sides 6
#define tree_branches 4         // at most
#define tree_branch_sides 4
#define tree_tiers 5            // at most
#define tree_tier_sides 8
#define tree_leaf_rough 0.18f   // how far in a ball's corners go, of its radius
#define tree_shades 0.1f        // its faces' colours differ by
// the most a tree has: its trunk, its branches, and a ball on each and on its trunk (more than a fir's tiers)
#define tree_points (tree_trunk_rings * tree_trunk_sides + tree_branches * tree_branch_sides * 2 + (tree_branches + 1) * rock_points)
#define tree_faces ((tree_trunk_rings * 2 * tree_trunk_sides - 4) + tree_branches * (4 * tree_branch_sides - 4) + (tree_branches + 1) * rock_faces)

// what a tree's to be, metres
typedef struct {
    byte kind;
    float height;
    float crown;        // its leaves' radius
    float trunk;        // its foot's radius
    float bare;         // how far up its leaves start, of its height
    color_rgb bark, leaf;
} tree_form;

typedef struct {
    float3 points[tree_points];
    int3 faces[tree_faces];
    int point_count, face_count;
    int bark_points, bark_faces;        // its trunk's and branches', they come first
    int trunk_points;
} tree_shape;

// a kind's usual proportions at a height
tree_form tree_form_new(byte kind, float height) {
    const tree_form forms[tree_kinds] = {
        { tree_fir, 1, 0.27f, 0.035f, 0.2f, { 134, 84, 64 }, { 84, 136, 72 } },
        { tree_broad, 1, 0.42f, 0.045f, 0.34f, { 124, 88, 66 }, { 118, 156, 66 } },
        { tree_tall, 1, 0.17f, 0.028f, 0.24f, { 190, 176, 156 }, { 158, 172, 70 } },
    };
    tree_form form = forms[kind % tree_kinds];
    form.height = height;
    form.crown *= height;
    form.trunk *= height;
    return form;
}

static inline void tree_face(tree_shape* tree, int a, int b, int c) {
    tree->faces[tree->face_count++] = (int3) { a, b, c };
}

// rings of corners along a path, closed at both ends; every ring faces the one way
static void tree_tube(tree_shape* tree, const float3* path, const float* radii, int rings, int sides, float3 way) {
    const int first = tree->point_count;
    const float3 u = float3_normalize(float3_cross(way, fabsf(way.x) < 0.7f ? (float3) { 1, 0, 0 } : float3_up));
    const float3 v = float3_cross(u, way);
    for (int r = 0; r < rings; r++) {
        for (int i = 0; i < sides; i++) {
            const float angle = i * 2 * (float) M_PI / sides;
            const float3 off = float3_add(float3_scale(u, cosf(angle)), float3_scale(v, sinf(angle)));
            tree->points[tree->point_count++] = float3_add(path[r], float3_scale(off, radii[r]));
        }
    }
    for (int r = 0; r < rings - 1; r++) {
        for (int i = 0; i < sides; i++) {
            const int a = first + r * sides + i, b = first + r * sides + (i + 1) % sides;
            tree_face(tree, a, a + sides, b);
            tree_face(tree, b, a + sides, b + sides);
        }
    }
    const int last = first + (rings - 1) * sides;
    for (int i = 1; i < sides - 1; i++) {
        tree_face(tree, first, first + i, first + i + 1);
        tree_face(tree, last, last + i + 1, last + i);
    }
}

// a cone of leaves, its rim ragged, hollowed a little underneath
static void tree_tier(tree_shape* tree, uint* state, float3 base, float radius, float height) {
    const int first = tree->point_count, top = first + tree_tier_sides, under = top + 1;
    const float turn = rock_next(state, 0, 2 * (float) M_PI);
    for (int i = 0; i < tree_tier_sides; i++) {
        const float angle = turn + i * 2 * (float) M_PI / tree_tier_sides, out = radius * rock_next(state, 0.8f, 1);
        tree->points[tree->point_count++] = float3_add(base, (float3) { out * cosf(angle), height * rock_next(state, -0.08f, 0.08f), out * sinf(angle) });
    }
    tree->points[tree->point_count++] = float3_add(base, (float3) { 0, height, 0 });
    tree->points[tree->point_count++] = float3_add(base, (float3) { 0, height * 0.2f, 0 });
    for (int i = 0; i < tree_tier_sides; i++) {
        const int a = first + i, b = first + (i + 1) % tree_tier_sides;
        tree_face(tree, a, top, b);
        tree_face(tree, under, a, b);
    }
}

// a ball of leaves, narrower to its top by so much
static void tree_ball(tree_shape* tree, uint* state, float3 middle, float3 half, float narrows) {
    rock_shape ball;
    rock_ball(&ball);
    const int first = tree->point_count;
    for (int i = 0; i < rock_points; i++) {
        const float3 p = float3_scale(ball.points[i], 1 - rock_next(state, 0, tree_leaf_rough));
        const float wide = 1 - narrows * p.y;
        tree->points[tree->point_count++] = float3_add(middle, (float3) { p.x * half.x * wide, p.y * half.y, p.z * half.z * wide });
    }
    for (int i = 0; i < rock_faces; i++) {
        tree_face(tree, first + ball.faces[i].x, first + ball.faces[i].y, first + ball.faces[i].z);
    }
}

// its height filled, and all but its trunk brought in or out to its crown's width
static void tree_fit(tree_shape* tree, const tree_form* form) {
    float low = 1e9f, high = -1e9f, wide = 0;
    for (int i = 0; i < tree->point_count; i++) {
        const float3 p = tree->points[i];
        low = fminf(low, p.y);
        high = fmaxf(high, p.y);
        wide = i < tree->trunk_points ? wide : fmaxf(wide, sqrtf(p.x * p.x + p.z * p.z));
    }
    for (int i = 0; i < tree->point_count; i++) {
        const float scale = i < tree->trunk_points ? 1 : form->crown / wide;
        const float3 p = tree->points[i];
        tree->points[i] = (float3) { p.x * scale, (p.y - low) / (high - low) * form->height, p.z * scale };
    }
}

void tree_generate(tree_shape* tree, uint seed, tree_form form) {
    uint state = seed_stream(seed, 0x0E);
    tree->point_count = tree->face_count = 0;
    const float height = form.height, crown = form.crown, bare = form.bare, leafy = 1 - bare;
    const float thick = fminf(form.trunk, crown * 0.5f);
    // its trunk, into its leaves
    const float lean = rock_next(&state, 0, 0.14f) * crown, bow = rock_next(&state, -0.1f, 0.1f) * crown;
    const float round = rock_next(&state, 0, 2 * (float) M_PI);
    const float3 aside = { cosf(round), 0, sinf(round) };
    const float ends = form.kind == tree_fir ? 0.85f : bare + leafy * 0.6f;
    float3 path[tree_trunk_rings];
    float radii[tree_trunk_rings];
    for (int i = 0; i < tree_trunk_rings; i++) {
        const float t = i / (float) (tree_trunk_rings - 1);
        path[i] = float3_scale(aside, lean * t * t + bow * sinf((float) M_PI * t));
        path[i].y = height * ends * t;
        radii[i] = thick * (i ? 0.8f - 0.55f * t : 1);      // its foot spreads
    }
    tree_tube(tree, path, radii, tree_trunk_rings, tree_trunk_sides, float3_up);
    tree->trunk_points = tree->point_count;
    // its branches: a fir's and a tall one's are short, a broad one's hold leaves of their own
    const int branches = form.kind == tree_broad ? seed_next_range(&state, 2, tree_branches + 1) : seed_next_range(&state, 1, 4);
    float3 tips[tree_branches];
    float way = rock_next(&state, 0, 2 * (float) M_PI);
    for (int i = 0; i < branches; i++) {
        way += 2 * (float) M_PI / branches + rock_next(&state, -0.4f, 0.4f);
        const float from = bare * rock_next(&state, 0.6f, 0.95f) / ends * (tree_trunk_rings - 1);
        const int ring = from < tree_trunk_rings - 2 ? (int) from : tree_trunk_rings - 2;
        const float3 root = float3_lerp(path[ring], path[ring + 1], fminf(from - ring, 1));
        const float out = crown * (form.kind == tree_broad ? rock_next(&state, 0.5f, 0.62f) : rock_next(&state, 0.35f, 0.5f));
        const float up = form.kind == tree_broad ? height * leafy * rock_next(&state, 0.2f, 0.42f) : out * rock_next(&state, 0.3f, 0.8f);
        const float3 along = { out * cosf(way), up, out * sinf(way) };
        tips[i] = float3_add(root, along);
        const float3 ends_at[2] = { root, tips[i] };
        const float thin[2] = { thick * 0.42f, thick * 0.16f };
        tree_tube(tree, ends_at, thin, 2, tree_branch_sides, float3_normalize(along));
    }
    tree->bark_points = tree->point_count;
    tree->bark_faces = tree->face_count;
    // its leaves
    const float3 top = path[tree_trunk_rings - 1];
    if (form.kind == tree_fir) {
        const int tiers = seed_next_range(&state, 3, tree_tiers + 1);
        for (int i = 0; i < tiers; i++) {
            const float t = i / (float) tiers, tall = height * leafy / tiers * (i == tiers - 1 ? 1 : 1.6f);
            const float3 base = { top.x * t, height * (bare + leafy * t), top.z * t };
            tree_tier(tree, &state, base, crown * (1 - 0.72f * t) * rock_next(&state, 0.88f, 1), tall);
        }
    } else if (form.kind == tree_broad) {
        tree_ball(tree, &state, (float3) { top.x, height * (bare + leafy * 0.62f), top.z },
            (float3) { crown * 0.7f, height * leafy * 0.38f, crown * 0.7f }, 0.12f);
        for (int i = 0; i < branches; i++) {
            const float size = crown * rock_next(&state, 0.34f, 0.46f);
            tree_ball(tree, &state, tips[i], (float3) { size, size * 0.8f, size }, 0.1f);
        }
    } else {
        tree_ball(tree, &state, (float3) { top.x, height * (bare + leafy * 0.5f), top.z }, (float3) { crown, height * leafy * 0.5f, crown }, 0.32f);
    }
    tree_fit(tree, &form);
}

// flat shaded as a rock is: every triangle its own three corners, one colour; its leaves lighter to its top, each tree a little
//  another green
void build_tree_mesh(MeshVertices* vertices, MeshIndicies* indices, MeshColors* colors, uint seed, tree_form form) {
    tree_shape tree;
    tree_generate(&tree, seed, form);
    const int count = tree.face_count * 3;
    resize_MeshVertices(vertices, count);
    resize_MeshIndicies(indices, count);
    resize_MeshColors(colors, count);
    uint state = seed_stream(seed, 0x0F);
    const float red = rock_next(&state, 0.82f, 1), green = rock_next(&state, 0.9f, 1);
    for (int i = 0; i < tree.face_count; i++) {
        const float3 points[3] = { tree.points[tree.faces[i].x], tree.points[tree.faces[i].y], tree.points[tree.faces[i].z] };
        const byte leaf = i >= tree.bark_faces;
        const color_rgb tint = leaf ? form.leaf : form.bark;
        const float shade = (1 - rock_next(&state, 0, tree_shades)) * (leaf ? 0.8f + 0.2f * points[0].y / form.height : 1);
        const color color = color_glow((color_rgb) { tint.r * shade * (leaf ? red : 1), tint.g * shade * (leaf ? green : 1), tint.b * shade }, 0);
        for (int k = 0; k < 3; k++) {
            vertices->value[i * 3 + k] = points[k];
            indices->value[i * 3 + k] = i * 3 + k;
            colors->value[i * 3 + k] = color;
        }
    }
}
