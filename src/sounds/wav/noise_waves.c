#define noise_wave_function(index, amplitude)\
    float noise_wave_##index(float time)\
    {\
        return amplitude * (time + (zox_rand() / (float) RAND_MAX) * 2.0f - 1.0f);\
    }

// added time

noise_wave_function(0, 0.04f)
noise_wave_function(1, 0.08f)
noise_wave_function(2, 0.12f)
noise_wave_function(3, 0.16f)

// deterministic noise from time, so a note sounds the same every time (rand isn't thread safe)
static inline float ambient_noise_seeded(float time, float seed) {
    const float x = sinf(time * 12989.8f + seed * 78.233f) * 43758.547f;
    return (x - floorf(x)) * 2.0f - 1.0f;
}
