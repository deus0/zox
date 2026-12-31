// strands: a line from a place on one bone to a place on another, thick or thin along it. A true bone is one or a few, a muscle's one from where it
//  starts to where it ends. Kept as short pieces, in the skin node's field with the masses

// a value along its few, soft from one to the next
static inline float strand_value(const float* values, int count, float t) {
    const float x = t * (count - 1);
    const int i = int_min(int_max(0, count - 2), (int) x);
    const float s = x - i;
    return count == 1 ? values[0] : values[i] + (values[i + 1] - values[i]) * s * s * (3 - 2 * s);
}

// a curve from start to end, its middle bow from the line between
static inline float3 strand_point(float3 start, float3 end, float3 bow, float t) {
    const float s = 1 - t, out = 4 * s * t;
    return float3_add(float3_add(float3_scale(start, s * s * (1 + 2 * t)), float3_scale(end, t * t * (3 - 2 * t))), float3_scale(bow, out));
}

// how far p is out of a piece, in voxels
static float strand_distance(const ModelStrand* s, float3 p) {
    const float3 line = float3_sub(s->to, s->from), off = float3_sub(p, s->from);
    const float t = clampf(float3_dot(off, line) / fmaxf(0.0001f, float3_dot(line, line)), 0, 1);
    const float3 away = float3_sub(off, float3_scale(line, t));
    const float w = s->width.x + (s->width.y - s->width.x) * t, d = s->depth.x + (s->depth.y - s->depth.x) * t;
    const float out = float3_dot(away, s->out), along = float3_dot(away, away) - out * out;
    const float x = fmaxf(0, along) / (w * w), y = out * out / (d * d), k = sqrtf(x + y);
    const float slope = sqrtf(x / (w * w) + y / (d * d));
    return slope < 0.0001f ? -fminf(w, d) : k * (k - 1) / slope;
}

// the pieces that can matter within reach of p, of those near (0 all of them), into found; how many. *any: is one of them that near itself
static int strand_find(const ModelStrands* strands, const int* nearby, int near_count, float3 p, float reach, int* found, byte* any) {
    int count = 0;
    for (int i = 0; i < (nearby ? near_count : strands->length); i++) {
        const int item = nearby ? nearby[i] : i;
        const ModelStrand* s = &strands->value[item];
        const float3 line = float3_sub(s->to, s->from), off = float3_sub(p, s->from);
        const float t = clampf(float3_dot(off, line) / fmaxf(0.0001f, float3_dot(line, line)), 0, 1);
        const float least = float3_length(float3_sub(off, float3_scale(line, t))) - fmaxf(fmaxf(s->width.x, s->width.y), fmaxf(s->depth.x, s->depth.y));
        *any |= least < reach;
        if (least < reach + s->blend) {
            found[count++] = item;
        }
    }
    return count;
}

typedef struct {
    int piece;                  // the nearest there, -1 none
    float seam;                 // how much further the next strand is
} StrandSeen;

// a muscle covers what it's this near level with, in heads: a bone or a tendon under it shows as a shape and not here and there
#define strand_covers 0.045f
#define strand_sheet 0.11f        // a strand all tendon is a sheet over what it lies on: seen from this deep, in heads, a narrow one from its width

// all, with the strands near p: a strand's own pieces meet as they are, one goes softly into the next
static float strand_field(const ModelStrands* strands, const int* nearby, int count, float3 p, float all, int* bone, StrandSeen* seen) {
    float shown = all;
    *seen = (StrandSeen) { -1, 1e6f };
    for (int i = 0; i < count;) {
        const ModelStrand* first = &strands->value[nearby[i]];
        float own = 1e6f;
        int piece = nearby[i];
        for (; i < count && strands->value[nearby[i]].strand == first->strand; i++) {
            const float away = strand_distance(&strands->value[nearby[i]], p);
            piece = away < own ? nearby[i] : piece;
            own = fminf(own, away);
        }
        if (first->hole) {
            all = fmaxf(all, -own);
            continue;
        }
        const ModelStrand* near_piece = &strands->value[piece];
        const float over = own - near_piece->over;
        if (over < shown) {
            *bone = near_piece->bone;
            *seen = (StrandSeen) { piece, shown - over };
            shown = over;
        } else {
            seen->seam = fminf(seen->seam, over - shown);
        }
        all = first->blend > 0.01f ? flesh_soft(all, own, first->blend) : fminf(all, own);
    }
    return all;
}
