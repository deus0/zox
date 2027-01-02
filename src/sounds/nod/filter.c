zox_tag(SoundLowPassNode);           // its "sound" below its "cutoff" (times the base's pitch), louder there by its "resonance"
zox_tag(SoundBandPassNode);          // its "sound" around its "cutoff", a narrower band the higher its "resonance"

static void sound_filter(const StackRun* run, byte is_band) {
    const SoundSignal sound = sound_input(run, zox_id(PinSound), 0);
    const SoundSignal cutoff = sound_input(run, zox_id(PinCutoff), 1);
    const SoundSignal resonance = sound_input(run, zox_id(PinResonance), 1);
    const float frequency = sound_run_frequency(run);
    SoundData* out = sound_output(run);
    SynthFilter filter = { 0 };
    for (uint j = 0; j < out->length; j++) {
        synth_filter(&filter, sound_signal_at(&sound, j), frequency * sound_signal_at(&cutoff, j),
            fmaxf(sound_signal_at(&resonance, j), 0.1f));
        out->value[j] = is_band ? filter.band : filter.low;
    }
}

static void sound_node_low_pass(const StackRun* run) {
    sound_filter(run, 0);
}

static void sound_node_band_pass(const StackRun* run) {
    sound_filter(run, 1);
}
