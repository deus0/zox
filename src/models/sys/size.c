// a size node: its run's size (model_run_size), a seeded box from its "min" to its "max", nodes after scale shapes to it
void model_size_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    const ushort inner_seed_shift = 39393;
    const float3* min = stack_input(s, zox_id(PinSize), zox_id(Float3Value));
    const float3* max = stack_input(s, zox_id(PinA), zox_id(Float3Value));
    if (!min || !max) {
        zox_loge("a size node has no min or max");
        return;
    }
    if (!run->seed) {
        run->seed = zox_getv(vox, Seed);
    }
    const float x = seed_rangef(run->seed, min->x, max->x);
    run->seed += inner_seed_shift;
    const float y = seed_rangef(run->seed, min->y, max->y);
    run->seed += inner_seed_shift;
    const float z = seed_rangef(run->seed, min->z, max->z);
    run->seed += inner_seed_shift;
    byte3 size = get_scaled_size(nodegraph_max_depth, (float3) { x, y, z });
    if (model_byte_input(s, zox_id(PinB))) {
        const float xz = (size.x + size.z) / 2.0f;
        size.x = xz;
        size.z = xz;
    } else if (model_byte_input(s, zox_id(PinC))) {
        const float xy = (size.x + size.y) / 2.0f;
        size.x = xy;
        size.y = xy;
    }
    run->size = size;
    run->sized = 1;
}
