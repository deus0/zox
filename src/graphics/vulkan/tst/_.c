#include "clear.c"
#include "shaders.c"
#include "dispose.c"
#include "skipped.c"
#include "busy.c"

void zox_tsts_vulkan() {
    zox_tst_add("vulkan_clear", zox_tst_vulkan_clear_ready, zox_tst_vulkan_clear_check, 60);
    zox_tst_add("vulkan_shaders", zox_tst_vulkan_shaders_ready, zox_tst_vulkan_shaders_check, 60);
    zox_tst_add("vulkan_dispose_program", zox_tst_vulkan_dispose_ready, zox_tst_vulkan_dispose_check, 60);
    zox_tst_add("vulkan_skipped_frames", zox_tst_vulkan_skipped_ready, zox_tst_vulkan_skipped_check, 60);
    zox_tst_add("vulkan_busy_uploads", zox_tst_vulkan_busy_ready, zox_tst_vulkan_busy_check, 60);
    zox_tst_set_manual("vulkan_busy_uploads");
}
