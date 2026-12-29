static inline float float_smooth(float t) {
    return t * t * (3 - 2 * t);
}

// how far closed its bell is, 0 open to 1
static inline float float_closed(float pulse) {
    const float t = pulse - floorf(pulse);
    return t < float_closes ? float_smooth(t / float_closes) : 1 - float_smooth((t - float_closes) / (1 - float_closes));
}

// how much it has closed in all its beats, one each: what it's pushed by over a frame is how much more it is, however long
static inline float float_closings(float pulse) {
    const float beats = floorf(pulse);
    return beats + float_smooth(fminf(1, (pulse - beats) / float_closes));
}

// its strokes along its way: a push as its bell closes, hardly any as it opens
static inline float float_stroke(float pulse) {
    const float t = pulse - floorf(pulse);
    return float_grip.x + (float_grip.y - float_grip.x) * (t < float_closes ? sinf((float) M_PI * t / float_closes) : 0);
}

// its way along the ground as it's let be, slow and never the same: where in its beats it is, each its own by its seed
static inline float3 float_wander(float pulse, lint seed, float3 up) {
    const float own = (seed & 1023) * 0.37f;
    const float turn = 2.3f * sinf(pulse * 0.41f + own) + 1.7f * sinf(pulse * 0.173f + own * 2.1f);
    return physics3_flatten((float3) { cosf(own + turn), 0, sinf(own + turn) }, up);
}
