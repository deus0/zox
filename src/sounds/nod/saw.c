zox_tag(SawNode);               // a saw, its pins the oscillator's, no harsh overtones (band limited)
zox_tag(PulseNode);             // a pulse, high for "pulse width" of its cycle, centred on 0

// a saw, or a pulse
static void sound_edged(const StackRun* run, byte is_pulse) {
    const SoundSignal amplitude = sound_input(run, zox_id(PinAmplitude), 1);
    const SoundSignal harmonic = sound_input(run, zox_id(PinHarmonic), 1);
    const SoundSignal phase = sound_input(run, zox_id(PinPhase), 0);
    const SoundSignal width = sound_input(run, zox_id(PinPulseWidth), 0.5f);
    const float frequency = sound_run_frequency(run);
    SoundData* out = sound_output(run);
    double turned = 0;      // cycles
    for (uint j = 0; j < out->length; j++) {
        const float dt = frequency * sound_signal_at(&harmonic, j) / sample_rate_f;
        const float cycle = (float) synth_advance(turned, sound_signal_at(&phase, j) / (2 * M_PI));
        out->value[j] = sound_signal_at(&amplitude, j) *
            (is_pulse ? synth_pulse(cycle, dt, sound_signal_at(&width, j)) : synth_saw(cycle, dt));
        turned = synth_advance(turned, dt);
    }
}

static void sound_node_saw(const StackRun* run) {
    sound_edged(run, 0);
}

static void sound_node_pulse(const StackRun* run) {
    sound_edged(run, 1);
}
