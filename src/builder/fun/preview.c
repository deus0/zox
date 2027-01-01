// A step of a graph as a picture, for a graph's view (ins/preview.c): what it put on its output, or placed, lit, seen from above a corner
//  - worked out here and not by a camera: it's there the same frame, and with no screen
//  - a shape or a mesh fills its picture whatever its size. A material's a ball of it. Numbers and places have none
#define builder_picture_size 144
#define builder_picture_fine 2          // pixels worked out across one of its
#define builder_picture_margin 0.06f
#define builder_picture_from 215        // degrees round it, and down on it
#define builder_picture_down 28

typedef struct {
    int side;                           // of what's worked out
    float* near;                        // how near what's in a pixel is, -FLT_MAX nothing
    float3* light;                      // its colour, 0 to 1
    float3 right, up, towards;          // the view's
    float2 middle;
    float scale;                        // pixels a metre
} builder_picture;

static float3 builder_picture_look(float from, float down) {
    const float a = from * degreesToRadians, b = down * degreesToRadians;
    return (float3) { sinf(a) * cosf(b), sinf(b), cosf(a) * cosf(b) };
}

static builder_picture builder_picture_new() {
    const int side = builder_picture_size * builder_picture_fine;
    builder_picture p = { .side = side, .near = zox_malloc(side * side * sizeof(float)), .light = builder_new(side * side, sizeof(float3)) };
    for (int i = 0; i < side * side; i++) {
        p.near[i] = -FLT_MAX;
    }
    p.towards = builder_picture_look(builder_picture_from, builder_picture_down);
    p.right = float3_normalize(float3_cross(float3_up, p.towards));
    p.up = float3_cross(p.towards, p.right);
    return p;
}

// a point in it: pixels, and how near
static float3 builder_picture_point(const builder_picture* p, float3 at) {
    return (float3) { (float3_dot(at, p->right) - p->middle.x) * p->scale + p->side * 0.5f, (float3_dot(at, p->up) - p->middle.y) * p->scale + p->side * 0.5f,
        float3_dot(at, p->towards) };
}

static float3 builder_picture_color(const builder_section* section, const builder_material* material, int vertex, float4 turn) {
    const float lit = builder_lit(float4_rotate_float3(turn, section->normals[vertex]), section->lost[vertex]);
    const float by = (lit + (1 - lit) * material->glow) * material->brightness / 255;
    const float3 fade = section->fades[vertex];
    return (float3) { float_min(1, material->fill.r * by * (1 - fade.x)), float_min(1, material->fill.g * by * (1 - fade.y)), float_min(1, material->fill.b * by * (1 - fade.z)) };
}

static void builder_picture_triangle(builder_picture* p, const float3* at, const float3* tint) {
    const float area = (at[1].x - at[0].x) * (at[2].y - at[0].y) - (at[2].x - at[0].x) * (at[1].y - at[0].y);
    if (float_abs(area) < 0.0001f) {
        return;
    }
    const int x0 = int_max(0, (int) floorf(fminf(at[0].x, fminf(at[1].x, at[2].x)))), x1 = int_min(p->side - 1, (int) ceilf(fmaxf(at[0].x, fmaxf(at[1].x, at[2].x))));
    const int y0 = int_max(0, (int) floorf(fminf(at[0].y, fminf(at[1].y, at[2].y)))), y1 = int_min(p->side - 1, (int) ceilf(fmaxf(at[0].y, fmaxf(at[1].y, at[2].y))));
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            const float2 o = { x + 0.5f, y + 0.5f };
            const float b = ((o.x - at[0].x) * (at[2].y - at[0].y) - (at[2].x - at[0].x) * (o.y - at[0].y)) / area;
            const float c = ((at[1].x - at[0].x) * (o.y - at[0].y) - (o.x - at[0].x) * (at[1].y - at[0].y)) / area;
            const float a = 1 - b - c, near = at[0].z * a + at[1].z * b + at[2].z * c;
            const int i = y * p->side + x;
            if (a >= 0 && b >= 0 && c >= 0 && near > p->near[i]) {
                p->near[i] = near;
                p->light[i] = float3_add(float3_add(float3_scale(tint[0], a), float3_scale(tint[1], b)), float3_scale(tint[2], c));
            }
        }
    }
}

static void builder_picture_mesh(builder_picture* p, const builder_run* run, const builder_mesh* mesh, const builder_place* place) {
    for (int i = 0; i < mesh->sections_count; i++) {
        const builder_section* section = &mesh->sections[i];
        const builder_material* material = section->material ? &run->materials[section->material - 1] : &builder_material_none;
        for (int j = 0; j + 2 < section->indices_count; j += 3) {
            float3 at[3], tint[3];
            for (int k = 0; k < 3; k++) {
                const int vertex = section->indices[j + k];
                at[k] = builder_picture_point(p, builder_place_point(place, section->vertices[vertex]));
                tint[k] = builder_picture_color(section, material, vertex, place->rotation);
            }
            builder_picture_triangle(p, at, tint);
        }
    }
}

// low and high of a mesh across the view and up it
static void builder_picture_bounds(const builder_picture* p, const builder_mesh* mesh, const builder_place* place, float2* low, float2* high) {
    for (int i = 0; i < mesh->sections_count; i++) {
        for (int j = 0; j < mesh->sections[i].vertices_count; j++) {
            const float3 point = builder_place_point(place, mesh->sections[i].vertices[j]);
            const float2 at = { float3_dot(point, p->right), float3_dot(point, p->up) };
            *low = (float2) { fminf(low->x, at.x), fminf(low->y, at.y) };
            *high = (float2) { fmaxf(high->x, at.x), fmaxf(high->y, at.y) };
        }
    }
}

static void builder_picture_fit(builder_picture* p, float2 low, float2 high) {
    const float across = fmaxf(0.0001f, fmaxf(high.x - low.x, high.y - low.y));
    p->middle = (float2) { (low.x + high.x) / 2, (low.y + high.y) / 2 };
    p->scale = p->side * (1 - 2 * builder_picture_margin) / across;
}

// what a run placed from its piece first on, each where it is
static void builder_picture_pieces(builder_picture* p, const builder_run* run, int first) {
    float2 low = float2_single(FLT_MAX), high = float2_single(-FLT_MAX);
    for (int pass = 0; pass < 2; pass++) {
        for (int i = first; i < run->pieces_count; i++) {
            const builder_place at = builder_piece_place(run, i);
            if (run->pieces[i].mesh && pass) {
                builder_picture_mesh(p, run, run->pieces[i].mesh, &at);
            } else if (run->pieces[i].mesh) {
                builder_picture_bounds(p, run->pieces[i].mesh, &at, &low, &high);
            }
        }
        if (!pass && high.x >= low.x) {
            builder_picture_fit(p, low, high);
        }
    }
}

static void builder_picture_one(builder_picture* p, const builder_run* run, const builder_mesh* mesh) {
    float2 low = float2_single(FLT_MAX), high = float2_single(-FLT_MAX);
    builder_picture_bounds(p, mesh, &builder_place_none, &low, &high);
    if (high.x >= low.x) {
        builder_picture_fit(p, low, high);
        builder_picture_mesh(p, run, mesh, &builder_place_none);
    }
}

static void builder_picture_ball(builder_picture* p, const builder_material* material) {
    const float radius = p->side * (0.5f - builder_picture_margin);
    for (int i = 0; i < p->side * p->side; i++) {
        const float x = (i % p->side + 0.5f - p->side * 0.5f) / radius, y = (i / p->side + 0.5f - p->side * 0.5f) / radius;
        if (x * x + y * y >= 1) {
            continue;
        }
        const float z = sqrtf(1 - x * x - y * y);
        const float3 normal = float3_add(float3_add(float3_scale(p->right, x), float3_scale(p->up, y)), float3_scale(p->towards, z));
        const float lit = builder_lit(normal, float2_zero), by = (lit + (1 - lit) * material->glow) * material->brightness / 255;
        p->near[i] = z;
        p->light[i] = (float3) { float_min(1, material->fill.r * by), float_min(1, material->fill.g * by), float_min(1, material->fill.b * by) };
    }
}

// its pixels, smoothed: 0 if there's nothing in it. It's freed
static byte builder_picture_done(builder_picture* p, TextureData* pixels) {
    const int all = builder_picture_fine * builder_picture_fine;
    byte any = 0;
    initialize_TextureData(pixels, builder_picture_size * builder_picture_size);
    for (int i = 0; i < builder_picture_size * builder_picture_size; i++) {
        float3 sum = float3_zero;
        int count = 0;
        for (int j = 0; j < all; j++) {
            const int at = (i / builder_picture_size * builder_picture_fine + j / builder_picture_fine) * p->side +
                i % builder_picture_size * builder_picture_fine + j % builder_picture_fine;
            if (p->near[at] > -FLT_MAX) {
                sum = float3_add(sum, p->light[at]);
                count++;
            }
        }
        const float by = count ? 255.0f / count : 0;
        pixels->value[i] = (color) { (byte) (sum.x * by), (byte) (sum.y * by), (byte) (sum.z * by), (byte) (255 * count / all) };
        any |= count > 0;
    }
    zox_free(p->near);
    zox_free(p->light);
    return any;
}

static void builder_picture_spawn(ecs* world, entity on, builder_picture* p) {
    TextureData pixels = { 0 };
    if (builder_picture_done(p, &pixels)) {
        const entity e = zox_new();
        zox_set_ptr(e, TextureData, pixels);
        zox_setv(e, TextureSize, int2_single(builder_picture_size));
        zox_set_parent_non_fragment(world, e, on);
        zox_set_link(world, on, TextureLink, e);
    }
    dispose_TextureData(&pixels);
}

// a step just run, pieces: how many its run had before it
static void builder_step_picture(const builder_step* s, int pieces) {
    const builder_run* run = s->run;
    const builder_value* out = builder_out(s);
    const byte type = out ? out->type : builder_nothing, placed = run->pieces_count > pieces;
    const byte shows = type == builder_is_geometry || type == builder_is_mesh || type == builder_is_material;
    if (!shows && !placed) {
        return;
    }
    builder_picture p = builder_picture_new();
    if (type == builder_is_geometry) {
        builder_mesh mesh = builder_mesh_of(out->geometry);
        builder_picture_one(&p, run, &mesh);
        builder_mesh_free(&mesh);
    } else if (type == builder_is_mesh) {
        builder_picture_one(&p, run, out->mesh);
    } else if (type == builder_is_material) {
        builder_picture_ball(&p, &out->material);
    } else {
        builder_picture_pieces(&p, run, pieces);
    }
    builder_picture_spawn(run->world, spawn_node_snapshot(run->world, run->preview, s->stack->step->node), &p);
}
