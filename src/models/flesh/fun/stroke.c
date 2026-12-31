// strokes: a brush's lines on a finished skin, raised or pressed in, after it has settled: a fold, a jaw line, the edge of an arm. A stroke goes by
//  the ways of a strand and its pieces are kept as one's, but how far it lies off the skin doesn't matter: it's drawn on what's under it
#define stroke_reach 0.3f               // from how far off, in heads: one on a front isn't on the back too

// how much of it there is along it: it comes on in its first quarter and goes in its last
static inline float stroke_end(float t) {
    const float x = clampf(4 * fminf(t, 1 - t), 0, 1);
    return x * x * (3 - 2 * x);
}

// how much is put on or taken off at p, which faces out, on a bone: strokes add up, one is its strongest piece
static float strokes_thick(const ModelStrokes* strokes, const ModelLimbs* limbs, float head, float3 p, float3 out, int bone) {
    float thick = 0;
    for (int i = 0; i < strokes->length && bone >= 0;) {
        const ModelStrand* first = &strokes->value[i];
        float own = 0;
        for (; i < strokes->length && strokes->value[i].strand == first->strand; i++) {
            const ModelStrand* s = &strokes->value[i];
            const float3 line = float3_sub(s->to, s->from), off = float3_sub(p, s->from);
            const float t = clampf(float3_dot(off, line) / fmaxf(0.0001f, float3_dot(line, line)), 0, 1);
            const float3 away = float3_sub(off, float3_scale(line, t));
            const float over = float3_dot(away, out), wide = s->width.x + (s->width.y - s->width.x) * t;
            const float square = (float3_dot(away, away) - over * over) / (wide * wide), depth = over / (stroke_reach * head);
            if (square >= 1 || depth * depth >= 1 || !pad_reaches(limbs, s->bone, bone)) {
                continue;
            }
            // soft it's a round hollow or swell, firm it comes to an edge at its middle
            const float x = square + (sqrtf(fmaxf(0, square)) - square) * s->firm;
            const float value = (s->high.x + (s->high.y - s->high.x) * t) * (1 - x) * (1 - x) * (1 - depth * depth);
            own = fabsf(value) > fabsf(own) ? value : own;
        }
        thick += own;
    }
    return thick;
}

// how much the strongest puts on or takes off: the skin moves no further, bar where some lie over each other
static float strokes_most(const ModelStrokes* strokes) {
    float most = 0;
    for (int i = 0; i < strokes->length; i++) {
        most = fmaxf(most, fmaxf(fabsf(strokes->value[i].high.x), fabsf(strokes->value[i].high.y)));
    }
    return most;
}
