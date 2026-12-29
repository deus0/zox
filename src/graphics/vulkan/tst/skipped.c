// tst: vulkan_skipped_frames, nothing to draw to (a minimised window, its surface lost): what's uploaded still goes to the gpu, and
//  what it replaced is freed
//  - a texture written each frame for 30 with no image to be had (vk_surface_lost), then frames again
//  - none was ever submitted: 2.5 GB in 6 seconds as a world loaded (2026-12-30)
//  - run: bash bsh/tst.sh vulkan_skipped_frames --vulkan
#define zox_tst_vulkan_skipped 30
static int zox_tst_vulkan_skipped_frames = 0;
static uint zox_tst_vulkan_skipped_texture = 0;
static ulong zox_tst_vulkan_skipped_fence = 0;
static ulong zox_tst_vulkan_skipped_presented = 0;
static int zox_tst_vulkan_skipped_kept = 0;         // what waits to be freed, as the frames begin to be skipped and at their end
static int zox_tst_vulkan_skipped_kept_after = 0;
static byte zox_tst_vulkan_skipped_done = 0;

byte zox_tst_vulkan_skipped_ready(ecs* world) {
    (void) world;
    const int2 size = { 16, 16 };
    static byte pixels[16 * 16 * 4];
    if (vk_frames_presented < 3) {
        return 0;
    }
    const int at = zox_tst_vulkan_skipped_frames++;
    if (at == 0) {
        zox_tst_vulkan_skipped_texture = spawn_gpu_texture_buffer();
        vk_surface_lost = 1;
        zox_tst_vulkan_skipped_kept = vk_garbage_count;
        zox_tst_vulkan_skipped_presented = vk_frames_presented;
    }
    if (at < zox_tst_vulkan_skipped) {
        memset(pixels, at, sizeof(pixels));
        vulkan_texture_data(zox_tst_vulkan_skipped_texture, size, pixels);
        if (at == 0) {
            zox_tst_vulkan_skipped_fence = zox_gpu_fence();
        }
        return 0;
    }
    if (at == zox_tst_vulkan_skipped) {
        zox_tst_vulkan_skipped_kept_after = vk_garbage_count;
        zox_tst_vulkan_skipped_done = zox_gpu_fence_done(zox_tst_vulkan_skipped_fence);
        zox_tst_check(vk_frames_presented == zox_tst_vulkan_skipped_presented, "frames were presented with nothing to draw to");
        vk_surface_lost = 0;
    }
    return vk_frames_presented >= zox_tst_vulkan_skipped_presented + 3;
}

void zox_tst_vulkan_skipped_check(ecs* world) {
    (void) world;
    zox_gpu_dispose_texture(zox_tst_vulkan_skipped_texture);
    zox_tst_check(zox_tst_vulkan_skipped_done, "the first skipped frame's upload was never done, [%i] frames on", zox_tst_vulkan_skipped);
    // a frame in flight's worth or two may wait
    zox_tst_check(zox_tst_vulkan_skipped_kept_after < zox_tst_vulkan_skipped_kept + zox_tst_vulkan_skipped / 2,
        "[%i] wait to be freed after [%i] skipped frames, [%i] before", zox_tst_vulkan_skipped_kept_after, zox_tst_vulkan_skipped,
        zox_tst_vulkan_skipped_kept);
    zox_tst_check(!vk_validation_errors, "[%i] validation errors", vk_validation_errors);
}
