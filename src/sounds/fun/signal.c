// What the sound nodes' kinds share (nod/): an input is another node's signal, or one number for every sample
static inline float sound_signal_at(const SoundSignal* signal, uint j) {
    return signal->samples ? signal->samples[j] : signal->value;
}

static SoundSignal sound_input(const SoundStep* step, entity role, float fallback) {
    const StackRun* run = step->run;
    ecs* world = run->world;
    const entity source = stack_input_source(run, role);
    if (source && zox_has(source, NodeOutput)) {
        const entity node = zox_get_parent(world, source);
        for (const StackStep* made = run->stack->steps; made < run->step; made++) {
            if (made->node == node) {
                return (SoundSignal) { step->signals + (made - run->stack->steps) * step->length, 0 };
            }
        }
        zox_loge("[sound_input] [%s]'s input [%s] reads a node after it", zox_getn(run->step->node), zox_get_name(role));
        return (SoundSignal) { NULL, fallback };
    }
    const float* value = stack_input(run, role, zox_id(FloatValue));
    return (SoundSignal) { NULL, value ? *value : fallback };
}
