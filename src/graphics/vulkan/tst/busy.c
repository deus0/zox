// tst: vulkan_busy_uploads, a buffer written while a frame still reads it takes new memory for what's written, not as much as it once had
//  - 1 MB written, then 32 times 256 bytes, each while the one before is read
//  - each took the 1 MB again: gigabytes as a window came back and every model was meshed through one grid buffer (2026-12-30)
//  - run: bash bsh/tst.sh vulkan_busy_uploads --vulkan --unity
#define zox_tst_vulkan_busy_big (1 << 20)
#define zox_tst_vulkan_busy_writes 32
static double zox_tst_vulkan_busy_taken = 0;
static byte zox_tst_vulkan_busy_kept = 0;       // the last bytes are there

// what the slabs' slots in use hold
static double zox_tst_vulkan_slabs_used() {
    double bytes = 0;
    for (uint d = 0; d < 2; d++) {
        for (uint c = vk_slab_min; c <= vk_slab_max; c++) {
            bytes += (double) (vk_slabs[d][c].next - vk_slabs[d][c].free_count) * vk_slab_size(c);
        }
    }
    return bytes;
}

byte zox_tst_vulkan_busy_ready(ecs* world) {
    (void) world;
    if (vk_frames_presented < 3 || !vulkan_frame_begin()) {
        return 0;
    }
    byte small[256];
    byte* big = calloc(1, zox_tst_vulkan_busy_big);
    const guint id = zox_gpu_storage_buffer(zox_tst_vulkan_busy_big, big);
    free(big);
    vk_buffer_of(id)->used = vk_serial_recording();
    const double before = zox_tst_vulkan_slabs_used();
    for (int i = 0; i < zox_tst_vulkan_busy_writes; i++) {
        memset(small, i, sizeof(small));
        zox_gpu_storage_upload(id, sizeof(small), small);
        vk_buffer_of(id)->used = vk_serial_recording();
    }
    zox_tst_vulkan_busy_taken = zox_tst_vulkan_slabs_used() - before;
    byte back[256] = { 0 };
    zox_tst_vulkan_busy_kept = zox_gpu_storage_read(id, 0, sizeof(back), back) && !memcmp(back, small, sizeof(back));
    zox_gpu_dispose_buffer(id);
    return 1;
}

void zox_tst_vulkan_busy_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_vulkan_busy_taken < zox_tst_vulkan_busy_big, "[%i] writes of 256 bytes took [%.0f] KB",
        zox_tst_vulkan_busy_writes, zox_tst_vulkan_busy_taken / 1024);
    zox_tst_check(zox_tst_vulkan_busy_kept, "the last bytes written aren't the buffer's");
    zox_tst_check(!vk_validation_errors, "[%i] validation errors", vk_validation_errors);
}
