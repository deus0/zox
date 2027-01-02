zox_tag(OscillatorNode);        // a sine of "amplitude" at "harmonic" times the base's pitch, its "phase" in radians
zox_tag(WobbleNode);            // a slow sine of "amplitude" at "hertz", whatever the base's pitch

// a sine at its pitch input (role) times frequency: a moving pitch adds its phase up a sample at a time
static void sound_sine(const StackRun* run, entity role, float frequency) {
    const SoundSignal amplitude = sound_input(run, zox_id(PinAmplitude), 1);
    const SoundSignal pitch = sound_input(run, role, 1);
    const SoundSignal phase = sound_input(run, zox_id(PinPhase), 0);
    SoundData* out = sound_output(run);
    double turned = 0;      // cycles
    for (uint j = 0; j < out->length; j++) {
        const float time = j / sample_rate_f;
        const float at = sound_signal_at(&pitch, j);        // before it's written over
        const double angle = pitch.samples ? 2 * M_PI * turned : 2 * at * M_PI * time * frequency;
        out->value[j] = sound_signal_at(&amplitude, j) * (float) sin(angle + sound_signal_at(&phase, j));
        if (pitch.samples) {
            turned = synth_advance(turned, frequency * at / sample_rate_f);
        }
    }
}

static void sound_node_oscillator(const StackRun* run) {
    sound_sine(run, zox_id(PinHarmonic), sound_run_frequency(run));
}

static void sound_node_wobble(const StackRun* run) {
    sound_sine(run, zox_id(PinHertz), 1);
}
