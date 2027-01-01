/*
 * Module: Lights3
 *
 *      - Events: observers that run once when a tag is added
 *
 * */

static void gpu_dispose_gpu_meshing_event(iter* it) {
    zox_sys_world();
    gpu_dispose_gpu_meshing(world);
}

static void gpu_restore_gpu_meshing_event(iter* it) {
    zox_sys_world();
    gpu_restore_gpu_meshing(world);
}

void zox_events_lights3(ecs* world) {
    zox_on_add(gpu_dispose_gpu_meshing_event, [none] apps.GpuDispose);
    zox_on_add(gpu_restore_gpu_meshing_event, [none] rendering.RenderingRestored);
    zox_on_add(chunk_light_generate_event, [out] core.GenerateCounter, [none] lights3.LightOctree, [none] core.Generating);
    zox_on_add(chunk_sunlit_generate_event, [out] core.GenerateCounter, [none] lights3.LightOctree,
        [none] lights3.SunnyChunk, [none] core.Generating);
}