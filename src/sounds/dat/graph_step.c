// what a node's input reads: another node's signal, or one number for every sample
typedef struct {
    const float* samples;
    float value;
} SoundSignal;

// a node as it runs
typedef struct {
    const StackRun* run;
    const float* signals;   // each step's, length samples each; only steps before its own are made
    float frequency;        // the base's pitch
    uint length;
} SoundStep;
