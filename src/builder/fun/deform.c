// A whole geometry bent out of shape along an axis, from its low end to its high one: cut into bands first (subdivide, slice), a face stays flat
typedef struct {
    int along, across, over;            // its axes, 0 to 2: the one it's bent out of shape along, a bend toward across
    float amount;                       // a twist's or a bend's degrees, a taper's high end of its low, how much wider a bulge's middle is
    float length;                       // of it
} builder_deformer;

// where a point goes: at its axes in the order of builder_deformer's, along from its low end, the others from its middle
typedef float3 builder_deforming(const builder_deformer* d, float3 at);

static float3 builder_twisted(const builder_deformer* d, float3 at) {
    const float turn = d->amount * degreesToRadians * at.x / d->length;
    return (float3) { at.x, at.y * cosf(turn) - at.z * sinf(turn), at.y * sinf(turn) + at.z * cosf(turn) };
}

static float3 builder_bent(const builder_deformer* d, float3 at) {
    const float whole = d->amount * degreesToRadians, turn = whole * at.x / d->length;
    if (fabsf(whole) < 1e-4f) {
        return at;
    }
    const float round = d->length / whole, off = round - at.y;
    return (float3) { off * sinf(turn), round - off * cosf(turn), at.z };
}

static float3 builder_tapered(const builder_deformer* d, float3 at) {
    const float wide = 1 + (d->amount - 1) * at.x / d->length;
    return (float3) { at.x, at.y * wide, at.z * wide };
}

static float3 builder_bulged(const builder_deformer* d, float3 at) {
    const float wide = 1 + d->amount * sinf(float_max(0, float_min(1, at.x / d->length)) * (float) M_PI);
    return (float3) { at.x, at.y * wide, at.z * wide };
}

typedef struct {
    builder_deformer by;
    builder_deforming* deforming;
    float3 from;                        // what its points are from: its middle, at its low end along
} builder_deformation;

static float3 builder_deform_point(const builder_deformation* d, float3 point) {
    const float3 off = float3_sub(point, d->from);
    const float in[3] = { off.x, off.y, off.z };
    const float3 to = d->deforming(&d->by, (float3) { in[d->by.along], in[d->by.across], in[d->by.over] });
    float out[3];
    out[d->by.along] = to.x;
    out[d->by.across] = to.y;
    out[d->by.over] = to.z;
    return float3_add(d->from, (float3) { out[0], out[1], out[2] });
}

// a way at a point after it
static float3 builder_deform_way(const builder_deformation* d, float3 at, float3 way) {
    return float3_normalize(float3_sub(builder_deform_point(d, float3_add(at, float3_scale(way, 0.001f))), builder_deform_point(d, at)));
}

// what's solid of it goes with it, each a box still
static builder_solid builder_deform_solid(const builder_deformation* d, const builder_solid* solid) {
    const float3 centre = solid->box.centre, up = solid->box.axes[1];
    const float half[3] = { solid->box.half.x, solid->box.half.y, solid->box.half.z };
    const float4 rotation = quaternion_rotate(quaternion_from_to(up, builder_deform_way(d, centre, up)), solid->rotation);
    float out[3];
    for (int i = 0; i < 3; i++) {
        const float3 by = float3_scale(solid->box.axes[i], half[i]);
        out[i] = float3_distance(builder_deform_point(d, float3_add(centre, by)), builder_deform_point(d, float3_sub(centre, by))) * 0.5f;
    }
    return (builder_solid) { obb_new(builder_deform_point(d, centre), rotation, (float3) { out[0], out[1], out[2] }), rotation };
}

// along: the axis from its low end to its high, toward: another, the next if it's the same
void builder_deform(builder_geometry* g, builder_deforming* deforming, byte along, byte toward, float amount) {
    float3 low, high;
    builder_bounds(g, &low, &high);
    const float from[3] = { low.x, low.y, low.z }, to[3] = { high.x, high.y, high.z };
    const int across = toward == along ? (along + 1) % 3 : toward, over = 3 - along - across;
    float middle[3] = { (low.x + high.x) * 0.5f, (low.y + high.y) * 0.5f, (low.z + high.z) * 0.5f };
    middle[along] = from[along];
    const builder_deformation d = { { along, across, over, amount, float_max(1e-6f, to[along] - from[along]) }, deforming, { middle[0], middle[1], middle[2] } };
    for (int i = 0; i < g->faces_count; i++) {
        const builder_face* f = &g->faces[i];
        for (int j = 0; f->flags & builder_smooth && j < f->count; j++) {
            builder_corner* corner = &g->corners[f->first + j];
            corner->normal = builder_deform_way(&d, g->points[corner->point], corner->normal);
        }
    }
    for (int i = 0; i < g->solids_count; i++) {
        g->solids[i] = builder_deform_solid(&d, &g->solids[i]);
    }
    for (int i = 0; i < g->points_count; i++) {
        g->points[i] = builder_deform_point(&d, g->points[i]);
    }
}
