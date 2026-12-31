// Light worked out as it's built and kept in a geometry's corners: how much of the sky and the sun doesn't get to each. Nothing's lit by a graph
//  without this, as before; what moves has none of it, nor does a sun that turns
#define builder_light_rays 24
#define builder_light_most 0.85f     // the darkest a corner gets
#define builder_light_off 0.01f      // metres off its face a ray starts

// what's in the way of light
typedef struct {
    const builder_geometry* g;
    float3* normals;
    float3* centres;
    float* sizes;                   // metres from a face's centre to its furthest corner
    int* close;                     // the faces something is within reach of (builder_shades_close)
    int* all;
    int close_count;
} builder_shades;

static builder_shades builder_shades_of(const builder_geometry* g) {
    const int count = g->faces_count;
    builder_shades shades = { g, builder_new(count, sizeof(float3)), builder_new(count, sizeof(float3)), builder_new(count, sizeof(float)), builder_new(count, sizeof(int)),
        builder_new(count, sizeof(int)), 0 };
    for (int i = 0; i < count; i++) {
        const builder_face* f = &g->faces[i];
        shades.all[i] = i;
        shades.normals[i] = builder_face_normal(g, f);
        shades.centres[i] = builder_face_centre(g, f);
        for (int j = 0; j < f->count; j++) {
            shades.sizes[i] = float_max(shades.sizes[i], float3_distance(shades.centres[i], builder_corner_at(g, f, j)));
        }
    }
    return shades;
}

static void builder_shades_free(builder_shades* shades) {
    zox_free(shades->normals);
    zox_free(shades->centres);
    zox_free(shades->sizes);
    zox_free(shades->close);
    zox_free(shades->all);
}

static void builder_shades_close(builder_shades* shades, float3 at, float reach) {
    shades->close_count = 0;
    for (int i = 0; i < shades->g->faces_count; i++) {
        if (float3_distance(shades->centres[i], at) < reach + shades->sizes[i]) {
            shades->close[shades->close_count++] = i;
        }
    }
}

// metres to the first face looking at where a line is from, most if there's none
static float builder_ray(const builder_shades* shades, const int* faces, int count, float3 from, float3 way, float most) {
    const builder_geometry* g = shades->g;
    const float3* normals = shades->normals;
    for (int k = 0; k < count; k++) {
        const int i = faces[k];
        const builder_face* f = &g->faces[i];
        const float facing = float3_dot(normals[i], way);
        if (facing > -0.0001f) {
            continue;
        }
        const float distance = float3_dot(float3_sub(builder_corner_at(g, f, 0), from), normals[i]) / facing;
        if (distance > 0 && distance < most && builder_face_has(g, f, normals[i], float3_add(from, float3_scale(way, distance)))) {
            most = distance;
        }
    }
    return most;
}

// one of builder_light_rays ways out of a face, more of them straight out than along it
static float3 builder_light_way(float3 normal, int ray) {
    const float out = sqrtf(1 - (ray + 0.5f) / builder_light_rays), along = sqrtf(1 - out * out), turn = ray * 2.39996f;
    const float3 way = { cosf(turn) * along, out, sinf(turn) * along };
    return float4_rotate_float3(quaternion_from_to(float3_up, normal), way);
}

typedef struct {
    float size;                     // metres apart it's worked out at
    float reach;                    // metres away that something still darkens
    float amount;
    float3 sun;                     // the way to it
    byte ground;                    // it stands on something, at its lowest
} builder_lighting;

static float2 builder_light_at(builder_shades* shades, const builder_lighting* light, float ground, float3 at, float3 normal) {
    float dark = 0, shadow = 0;
    if (builder_contains(shades->g, at)) {      // under something: or it'd be light along its foot
        return (float2) { builder_light_most, 1 };
    }
    builder_shades_close(shades, at, light->reach);
    for (int i = 0; i < builder_light_rays; i++) {
        const float3 way = builder_light_way(normal, i);
        float distance = builder_ray(shades, shades->close, shades->close_count, at, way, light->reach);
        distance = light->ground && way.y < -0.0001f ? float_min(distance, float_max(0, at.y - ground) / -way.y) : distance;
        dark += (1 - float_min(1, distance / light->reach)) / builder_light_rays;
    }
    // its edge soft, as wide as four suns
    for (int i = 0; i < 4 && float3_dot(normal, light->sun) > 0; i++) {
        const float3 off = { i & 1 ? 0.03f : -0.03f, 0, i & 2 ? 0.03f : -0.03f };
        shadow += builder_ray(shades, shades->all, shades->g->faces_count, at, float3_normalize(float3_add(light->sun, off)), 1000) < 1000 ? 0.25f : 0;
    }
    return (float2) { float_min(builder_light_most, dark * light->amount), shadow };
}

// all of it cut so there's a corner every size metres, then each corner lit
void builder_light(builder_geometry* g, const builder_lighting* light) {
    builder_geometry was = { 0 };
    builder_geometry_add(&was, g);
    float3 low = float3_single(FLT_MAX), high = float3_single(-FLT_MAX);
    for (int i = 0; i < g->points_count; i++) {
        low = float3_min(low, g->points[i]);
        high = float3_max(high, g->points[i]);
    }
    const float3 ways[] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
    const float size = float_max(0.1f, light->size);
    for (int i = 0; i < 3 && g->points_count; i++) {
        const float from = float3_dot(low, ways[i]), to = float3_dot(high, ways[i]);
        const int cells = int_min(64, (int) ceilf((to - from) / size));
        for (int j = 1; j < cells; j++) {
            builder_slice(g, &builder_pick_all, float3_scale(ways[i], from + (to - from) * j / cells), ways[i]);
        }
    }
    builder_shades shades = builder_shades_of(&was);
    for (int i = 0; i < g->faces_count; i++) {
        const builder_face* f = &g->faces[i];
        const float3 normal = builder_face_normal(g, f), centre = builder_face_centre(g, f);
        for (int j = 0; j < f->count; j++) {
            const float3 at = builder_corner_at(g, f, j), in = float3_sub(centre, at);
            // a little in from its edge, or what's beside it is in the way
            const float3 from = float3_add(at, float3_scale(in, float_min(0.5f, 2 * builder_light_off / float_max(0.0001f, float3_length(in)))));
            builder_corner* corner = &g->corners[f->first + j];
            const float2 lost = builder_light_at(&shades, light, low.y, float3_add(from, float3_scale(normal, builder_light_off)), normal);
            corner->dark = lost.x;
            corner->shadow = lost.y;
        }
    }
    builder_shades_free(&shades);
    builder_geometry_free(&was);
}
