// no gpu: no 3D texture is made
guint zox_gpu_texture3_make(int3 size, const void* rgba) { return 0; }
void zox_gpu_bind_texture3(guint id) { }
void zox_gpu_dispose_texture3(guint id) { }
