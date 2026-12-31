/*
 *  Post Processing: a render camera's view drawn on its canvas through one pass (res/shaders/render_texture_rgb.frag)
 *
 *      - effects: blur, vignette, under water tint, eyelids (a camera's values, com), outlines, the tonemap, bloom; the
 *        pass reads them from its render texture's camera as it draws (fun/pass.c)
 *      - colour grading: a camera's own exposure, contrast, saturation and temperature (camera_set_grading, fun/grading.c)
 *      - pixelation: a camera's view in big pixels, so many rows high (CameraPixelRows, fun/pixelation.c)
 *      - its colour target: half floats while a tonemap is on (doc/plans/hdr.md), else bytes
 *      - settings PostProcessing, Camera Outlines, Tonemap, Bloom, Colour Grading, Pixelation and HDR (--nopost, --outlines / --nooutlines,
 *        --tonemap <n>, --bloom / --nobloom, --grading / --nograding, --pixelation / --nopixelation, --hdr / --nohdr: the screen in hdr, vulkan, fun/output.c)
 *      - its material: rendering2/mat/render_texture.c; tests: ui/render_textures/tst (eyelids, hdr_target)
 *
 * */
#include "com/_.c"
#include "set/_.c"
#include "fun/_.c"
#include "eve/_.c"
#include "pre/_.c"
#ifdef zox_tests
#include "tst/_.c"
#include "tst/grading.c"
#include "tst/pixelation.c"
#endif

void import_post_processing(ecs* world) {
    zox_module(post_processing);
    zox_components_post_processing(world);
    spawn_prefabs_post_processing(world);
    static const char* launch_args[] = { "--outlines", "--nooutlines", "--tonemap", "--bloom", "--nobloom", "--grading", "--nograding",
        "--pixelation", "--nopixelation", "--hdr", "--nohdr", "--hdr-canvas" };
    spawn_launch_args(world, zox_lookup(world, "post_processing"), launch_args,
        sizeof(launch_args) / sizeof(*launch_args));
    // hdr output (fun/output.c): the frame into its canvas before the cameras, encoded after everything's drawn, run by
    //  the camera and app systems (graphics/dat/hdr_output.c)
    zox_hdr_output_begin = hdr_output_begin;
    zox_hdr_output_end = hdr_output_end;
#ifdef zox_tests
    zox_tsts_noise_setting(world);
    zox_tsts_grading_setting(world);
    zox_tsts_pixelation_setting(world);
#endif
}
