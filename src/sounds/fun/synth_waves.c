// What the synths and the sound nodes' kinds make their waves of: a saw and a pulse with no aliasing, a filter
// smooths a saw or pulse's jump, dt is the phase step a sample
static inline float synth_blep(float t, float dt) {
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1;
    }
    if (t > 1 - dt) {
        t = (t - 1) / dt;
        return t * t + t + t + 1;
    }
    return 0;
}

static inline float synth_saw(float phase, float dt) {
    return 2 * phase - 1 - synth_blep(phase, dt);
}

// a pulse, high for width of its cycle, centred on 0: its average (its width's offset from half) taken off, it shifted
//  the whole mix
static inline float synth_pulse(float phase, float dt, float width) {
    float shifted = phase + 1 - width;
    shifted -= floorf(shifted);
    return (phase < width ? 1.0f : -1.0f) + synth_blep(phase, dt) - synth_blep(shifted, dt) - (2 * width - 1);
}

static inline double synth_advance(double phase, double step) {
    phase += step;
    return phase - floor(phase);
}

// a state variable filter (trapezoidal), low and band pass outputs
typedef struct {
    float ic1;
    float ic2;
    float low;
    float band;
} SynthFilter;

static inline void synth_filter(SynthFilter* f, float x, float cutoff, float q) {
    cutoff = clampf(cutoff, 20, sample_rate_f * 0.45f);
    const float g = tanf(M_PI * cutoff / sample_rate_f);
    const float k = 1 / q;
    const float a1 = 1 / (1 + g * (g + k));
    const float a2 = g * a1;
    const float a3 = g * a2;
    const float v3 = x - f->ic2;
    const float v1 = a1 * f->ic1 + a2 * v3;
    const float v2 = f->ic2 + a2 * f->ic1 + a3 * v3;
    f->ic1 = 2 * v1 - f->ic1;
    f->ic2 = 2 * v2 - f->ic2;
    f->low = v2;
    f->band = v1;
}
