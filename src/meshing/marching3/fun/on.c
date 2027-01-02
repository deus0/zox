// are models and bodies made smooth now: Smooth Models, and GPU Meshing that it's under
static inline byte models_smooth() {
    return zox_marching_models && zox_chunks3_gpu_meshing;
}
