// Two closed shapes made one: what one takes out of another, what they share, all of both with nothing hidden in it. Each face is cut by the other's
//  faces it's by, and its parts kept or not by which side of the other they're on: any shape by any other, where a cut's hole (fun/split.c) is a box
// whether part of a face is kept, by the other shape and a point just before the part and one just behind it. A face the two share is the first's alone
typedef byte builder_keeping(const builder_geometry* other, float3 before, float3 behind);

static byte builder_keeps_seen(const builder_geometry* other, float3 before, float3 behind) {
    (void) behind;
    return !builder_contains(other, before);
}

static byte builder_keeps_outside(const builder_geometry* other, float3 before, float3 behind) {
    (void) before;
    return !builder_contains(other, behind);
}

static byte builder_keeps_inside(const builder_geometry* other, float3 before, float3 behind) {
    (void) before;
    return builder_contains(other, behind);
}

static byte builder_keeps_all_in(const builder_geometry* other, float3 before, float3 behind) {
    return builder_contains(other, before) && builder_contains(other, behind);
}

static byte builder_keeps_all_out(const builder_geometry* other, float3 before, float3 behind) {
    return !builder_contains(other, before) && !builder_contains(other, behind);
}

// what's kept of g's faces by other added to out, each whole if all of it is
static void builder_faces_keep(builder_geometry* out, const builder_geometry* g, const builder_geometry* other, builder_keeping* keeps, byte flags) {
    builder_poly* parts = zox_malloc(builder_pieces_most * sizeof(builder_poly));
    builder_bound all;
    builder_bounds(other, &all.low, &all.high);
    for (int i = 0; i < g->faces_count; i++) {
        builder_poly whole = builder_poly_of(g, &g->faces[i]);
        const float3 off = float3_scale(builder_face_normal(g, &g->faces[i]), builder_split_reach * 4);
        const builder_bound bound = builder_poly_bound(&whole);
        whole.flags = (whole.flags & ~builder_last) | flags;
        parts[0] = whole;
        const int count = builder_bounds_meet(&bound, &all) ? builder_pieces_cut(other, parts) : 1;
        int kept = 0;
        for (int j = 0; j < count; j++) {
            const float3 middle = builder_poly_centre(&parts[j]);
            if (keeps(other, float3_add(middle, off), float3_sub(middle, off))) {
                parts[kept++] = parts[j];
            }
        }
        parts[0] = kept == count ? whole : parts[0];
        for (int j = 0; j < (kept == count ? 1 : kept); j++) {
            builder_poly_add(out, &parts[j]);
        }
    }
    zox_free(parts);
}

// g's faces and by's in place of g's: by's are its last, of by's materials
static void builder_faces_both(builder_geometry* g, const builder_geometry* by, builder_keeping* own, builder_keeping* others, byte inward) {
    builder_geometry out = { 0 }, theirs = { 0 };
    builder_faces_keep(&out, g, by, own, 0);
    builder_faces_keep(&theirs, by, g, others, builder_last);
    if (inward) {
        builder_flip(&theirs, &builder_pick_all);
    }
    builder_geometry_add(&out, &theirs);
    builder_geometry_free(&theirs);
    builder_points_weld(&out);
    out.solids = g->solids;
    out.solids_count = g->solids_count;
    out.solids_held = g->solids_held;
    g->solids = NULL;
    builder_geometry_free(g);
    *g = out;
}

// by taken out of g
void builder_carve(builder_geometry* g, const builder_geometry* by) {
    builder_faces_both(g, by, builder_keeps_outside, builder_keeps_all_in, 1);
    for (int i = 0; i < by->solids_count; i++) {
        builder_solids_cut(g, &by->solids[i].box);
    }
}

// only what's in both, a box round it solid
void builder_overlap(builder_geometry* g, const builder_geometry* by) {
    float3 low, high;
    builder_faces_both(g, by, builder_keeps_inside, builder_keeps_all_in, 0);
    builder_bounds(g, &low, &high);
    g->solids_count = 0;
    if (g->faces_count) {
        builder_solid_add(g, float3_mid(low, high), quaternion_identity, float3_scale(float3_sub(high, low), 0.5f));
    }
}

// all of both, with nothing hidden in it
void builder_unite(builder_geometry* g, const builder_geometry* by) {
    builder_faces_both(g, by, builder_keeps_seen, builder_keeps_all_out, 0);
    for (int i = 0; i < by->solids_count; i++) {
        builder_solid_add(g, by->solids[i].box.centre, by->solids[i].rotation, by->solids[i].box.half);
    }
}
