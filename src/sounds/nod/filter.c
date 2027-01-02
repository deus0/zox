zox_tag(LowPassNode);           // its "sound" below its "cutoff" (times the base's pitch), louder there by its "resonance"
zox_tag(BandPassNode);          // its "sound" around its "cutoff", a narrower band the higher its "resonance"

static void sound_filter(const SoundStep* step, byte is_band, float* samples) {
    const SoundSignal sound = sound_input(step, zox_id(PinSound), 0);
    const SoundSignal cutoff = sound_input(step, zox_id(PinCutoff), 1);
    const SoundSignal resonance = sound_input(step, zox_id(PinResonance), 1);
    SynthFilter filter = { 0 };
    for (uint j = 0; j < step->length; j++) {
        synth_filter(&filter, sound_signal_at(&sound, j), step->frequency * sound_signal_at(&cutoff, j),
            fmaxf(sound_signal_at(&resonance, j), 0.1f));
        samples[j] = is_band ? filter.band : filter.low;
    }
}

static void sound_node_low_pass(const SoundStep* step, float* samples) {
    sound_filter(step, 0, samples);
}

static void sound_node_band_pass(const SoundStep* step, float* samples) {
    sound_filter(step, 1, samples);
}
