// tst: cube_gpu_gone, a cube spawned while the gpu is let go of (a minimised window) is drawn once it's back
//  - a plain one and a textured one: both spawn, their materials made by the restore
//  - the sky's clouds are plain ones, spawned once: a world loaded while minimised had none (2026-12-30)
//  - run: bash bsh/tst.sh cube_gpu_gone --vulkan --unity
static byte zox_tst_cube_gone_stage = 0;
static entity zox_tst_cube_gone[2];
static guint zox_tst_cube_gone_early = 0;

byte zox_tst_cube_gone_ready(ecs* world) {
    zox_tst_waiting = "the cubes' shaders";
    if (!zox_valid(shader_basic3) || !zox_getv(shader_basic3, ShaderGPULink).x || !zox_valid(shader_textured3D) ||
        !zox_getv(shader_textured3D, ShaderGPULink).x)
    {
        return 0;
    }
    if (zox_tst_cube_gone_stage == 0) {
        opengl_dispose_resources(world);
        zox_tst_cube_gone[0] = spawn_cube(world, prefab_cube, float3_zero, 1);
        zox_tst_cube_gone[1] = spawn_cube_textured(world, prefab_cube_textured, 0, float3_zero, 1);
        for (int i = 0; i < 2; i++) {
            zox_tst_cube_gone_early |= zox_valid(zox_tst_cube_gone[i]) ? zox_getv(zox_tst_cube_gone[i], MaterialGPULink) : 0;
        }
        opengl_restore_resources(world);
    }
    return ++zox_tst_cube_gone_stage > 3;
}

void zox_tst_cube_gone_check(ecs* world) {
    static const char* names[2] = { "plain", "textured" };
    zox_tst_check(!zox_tst_cube_gone_early, "a material was made with the gpu let go of");
    for (int i = 0; i < 2; i++) {
        const entity e = zox_tst_cube_gone[i];
        zox_tst_check(zox_valid(e), "the %s cube wasn't spawned", names[i]);
        if (!zox_valid(e)) {
            continue;
        }
        zox_tst_check(zox_getv(e, MaterialGPULink), "the %s cube has no material once the gpu is back", names[i]);
        zox_tst_check(zox_getv(e, MeshGPULink).x, "the %s cube has no mesh once the gpu is back", names[i]);
        zox_delete(e);
    }
}
