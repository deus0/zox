// what a node's input reads: a sound another node made, or one number for every sample
typedef struct {
    const float* samples;
    float value;
} SoundSignal;
