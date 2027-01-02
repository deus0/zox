zox_tag(OscillatorNode);        // a sine of "amplitude" at "harmonic" times the base's pitch, its "phase" in radians
zox_tag(WobbleNode);            // a slow sine of "amplitude" at "hertz", whatever the base's pitch

// a sine at its pitch input (role) times frequency: a moving pitch adds its phase up a sample at a time
static void sound_sine(const SoundStep* step, entity role, float frequency, float* samples) {
    const SoundSignal amplitude = sound_input(step, zox_id(PinAmplitude), 1);
    const SoundSignal pitch = sound_input(step, role, 1);
    const SoundSignal phase = sound_input(step, zox_id(PinPhase), 0);
    double turned = 0;      // cycles
    for (uint j = 0; j < step->length; j++) {
        const float time = j / sample_rate_f;
        const double angle = pitch.samples ? 2 * M_PI * turned : 2 * pitch.value * M_PI * time * frequency;
        samples[j] = sound_signal_at(&amplitude, j) * (float) sin(angle + sound_signal_at(&phase, j));
        if (pitch.samples) {
            turned = synth_advance(turned, frequency * pitch.samples[j] / sample_rate_f);
        }
    }
}

static void sound_node_oscillator(const SoundStep* step, float* samples) {
    sound_sine(step, zox_id(PinHarmonic), step->frequency, samples);
}

static void sound_node_wobble(const SoundStep* step, float* samples) {
    sound_sine(step, zox_id(PinHertz), 1, samples);
}
