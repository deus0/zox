// Keep sampling the button while its new pixels wait for upload. Reading the screen while
// waiting would drain the GPU and hide starvation, so only capture before and after the updates.
#define zox_tst_texture_stress_updates 63
static entity zox_tst_texture_canvas, zox_tst_texture_button;
static int zox_tst_texture_step, zox_tst_texture_updates;
static int2 zox_tst_texture_point;
static byte zox_tst_texture_stress;
static uint zox_tst_texture_images_start, zox_tst_texture_uploads_start;
static byte* zox_tst_texture_screens[2];     // before the updates, after
static int2 zox_tst_texture_size;

static void zox_tst_texture_update_setup(byte stress) {
    zox_tst_texture_canvas = zox_tst_texture_button = 0;
    zox_tst_texture_step = zox_tst_texture_updates = 0;
    zox_tst_texture_point = int2_zero;
    zox_tst_texture_stress = stress;
    zox_tst_texture_images_start = zox_tst_texture_uploads_start = 0;
}

static void zox_tst_texture_update_normal_setup(void) {
    zox_tst_texture_update_setup(0);
}

static void zox_tst_texture_update_stress_setup(void) {
    zox_tst_texture_update_setup(1);
}

static byte zox_tst_texture_update_ready(ecs* world) {
    zox_tst_progress(zox_tst_texture_updates);
    if (!zox_tst_texture_button) {
        zox_tst_texture_canvas = zox_tst_ui_fixture_canvas(world);
        if (zox_tst_texture_canvas) {
            zox_tst_texture_button = zox_tst_ui_color_button(world, zox_tst_texture_canvas, int2_zero, float2_half,
                zox_tst_ui_red, NULL);
            zox_remove(zox_tst_texture_button, TextureMask);    // its own pixels, uploaded as they are
        }
        return 0;
    }
    if (zox_tst_texture_step == 0) {
        if (!zox_getv(zox_tst_texture_button, TextureGPULink) || zox_has(zox_tst_texture_button, TextureDirty) ||
            !zox_get(zox_tst_texture_button, TextureData)->length || !zox_tst_ui_drawn(world) ||
            !zox_tst_ui_pointer_position(world, zox_tst_texture_canvas, zox_tst_texture_button, &zox_tst_texture_point))
        {
            return 0;
        }
        zox_tst_texture_screens[0] = zox_tst_screen(&zox_tst_texture_size);
        if (!zox_tst_texture_screens[0]) {
            return 0;
        }
    } else if (zox_tst_texture_step == 2) {
        TextureData* data = zox_getm(zox_tst_texture_button, TextureData);
        zox_tst_texture_updates++;
        const color next = zox_tst_texture_updates & 1 ? zox_tst_ui_green : zox_tst_ui_red;
        for (int i = 0; i < data->length; i++) {
            data->value[i] = next;
        }
        zox_add(zox_tst_texture_button, TextureDirty);
#ifdef zox_vulkan
        if (zox_tst_texture_updates == 1) {
            zox_tst_texture_images_start = zox_tst_vulkan_texture_stats.images;
            zox_tst_texture_uploads_start = zox_tst_vulkan_texture_stats.uploads;
        }
#endif
    } else if (zox_tst_texture_step == 3) {
        zox_tst_waiting = "the visible button's texture updates";
        if (zox_has(zox_tst_texture_button, TextureDirty)) {
            return 0;
        }
        if (zox_tst_texture_stress && zox_tst_texture_updates < zox_tst_texture_stress_updates) {
            zox_tst_texture_step = 2;
            return 0;
        }
        zox_tst_texture_screens[1] = zox_tst_screen(&zox_tst_texture_size);
        if (!zox_tst_texture_screens[1]) {
            return 0;
        }
    } else if (zox_tst_texture_step == 4) {
        const char* shots[] = { "before", "after" };
        const color expected[] = { zox_tst_ui_red,
            zox_tst_texture_updates & 1 ? zox_tst_ui_green : zox_tst_ui_red };
        for (int i = 0; i < 2; i++) {
            zox_tst_check(zox_tst_ui_pixel_is(zox_tst_texture_screens[i], zox_tst_texture_size, zox_tst_texture_point, expected[i]),
                "wrong button color in %s", shots[i]);
            zox_tst_look(shots[i], zox_tst_texture_screens[i], zox_tst_texture_size);
            free(zox_tst_texture_screens[i]);
            zox_tst_texture_screens[i] = NULL;
        }
#ifdef zox_vulkan
        if (zox_tst_texture_stress) {
            const uint images = zox_tst_vulkan_texture_stats.images - zox_tst_texture_images_start;
            const uint uploads = zox_tst_vulkan_texture_stats.uploads - zox_tst_texture_uploads_start;
            zox_log("[tst] [metric] texture_update_stress: [%i] updates, [%u] uploads, [%u] new images",
                zox_tst_texture_updates, uploads, images);
            zox_tst_check(uploads >= zox_tst_texture_stress_updates, "only [%u] uploads completed", uploads);
            zox_tst_check(images <= 2, "[%u] image allocations during repeated updates", images);
        }
#endif
        return 1;
    }
    zox_tst_texture_step++;
    return 0;
}
