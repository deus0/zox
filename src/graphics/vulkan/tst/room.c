// tst: vulkan_compute_room, a frame takes more dispatches till half of its rings are used, the rest kept for its draws
//  - the most dispatched at once after it's said yes still fits: half the rings pushed on top, none refused
//  - run: bash bsh/tst.sh vulkan_compute_room --vulkan --unity
static byte zox_tst_vulkan_room_at_first = 0;
static byte zox_tst_vulkan_room_at_half = 0;
static byte zox_tst_vulkan_room_kept = 0;

byte zox_tst_vulkan_room_ready(ecs* world) {
    (void) world;
    if (vk_frames_presented < 3) {
        return 0;
    }
    // its rings as at a frame's start, put back after
    vulkan_frame_wait();
    const int index = vk_ctx->ring_index;
    const VkDeviceSize used = vk_ctx->ring_used;
    byte* data = calloc(1, vk_ring_size);
    VkBuffer buffer;
    uint offset;
    zox_tst_vulkan_room_at_first = zox_gpu_compute_room();
    while (vk_ctx->ring_index < vk_rings_max / 2 - 1) {
        vulkan_ring_push(data, vk_ring_size, &buffer, &offset);
    }
    zox_tst_vulkan_room_kept = zox_gpu_compute_room();
    for (int i = 0; i < vk_rings_max / 2; i++) {
        zox_tst_vulkan_room_kept &= vulkan_ring_push(data, vk_ring_size, &buffer, &offset);
    }
    zox_tst_vulkan_room_at_half = zox_gpu_compute_room();
    free(data);
    vk_ctx->ring_index = index;
    vk_ctx->ring_used = used;
    return 1;
}

void zox_tst_vulkan_room_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_vulkan_room_at_first, "a new frame has no room");
    zox_tst_check(zox_tst_vulkan_room_kept, "half the rings didn't fit after the last yes");
    zox_tst_check(!zox_tst_vulkan_room_at_half, "past half its rings the frame still takes more");
}
