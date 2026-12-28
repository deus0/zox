// tst: restore_smoke_cube, a red geometry cube still draws after the gpu's resources are disposed and restored
//  - the render_smoke fixture for the cube, then opengl_dispose_resources and opengl_restore_resources mid test
//  - checks both screens (before the dispose and after the restore) have red cube pixels
byte zox_tst_restore_smoke_stage = 0;
uint zox_tst_restore_smoke_calls = 0;
double zox_tst_restore_smoke_ms = 0;
static byte* zox_tst_restore_smoke_screens[2] = { NULL, NULL };     // before the dispose, after the restore
static int2 zox_tst_restore_smoke_size;

byte zox_tst_restore_smoke_ready(ecs* world) {
    if (zox_tst_restore_smoke_stage == 0) {
        zox_tst_waiting = "the app and basic 3D shader";
        if (!zox_valid(main_app) || !zox_has(main_app, ShadersReady) || !zox_valid(shader_basic3) ||
            !zox_getv(shader_basic3, ShaderGPULink).x)
        {
            return 0;
        }
        if (zox_tst_render_smoke_spawn(world)) {
            return 1;
        }
        zox_tst_restore_smoke_stage = 1;
        return 0;
    }
    if (zox_tst_restore_smoke_stage == 1) {
        zox_tst_waiting = "the cube upload and camera pass";
        if (zox_tst_render_smoke_drawn(world)) {
            zox_tst_restore_smoke_stage = 2;
        }
        return 0;
    }
    if (zox_tst_restore_smoke_stage == 2) {
        zox_tst_waiting = "the screen's pixels before";
        zox_tst_restore_smoke_screens[0] = zox_tst_screen(&zox_tst_restore_smoke_size);
        if (zox_tst_restore_smoke_screens[0]) {
            opengl_dispose_resources(world);
            zox_tst_restore_smoke_stage = 3;
        }
        return 0;
    }
    if (zox_tst_restore_smoke_stage == 3) {
        zox_tst_waiting = "three calls before the restore";
        if (++zox_tst_restore_smoke_calls >= 3) {
            zox_tst_restore_smoke_ms = get_time_ms();
            opengl_restore_resources(world);
            zox_tst_render_smoke_passes = zox_tst_camera_render_passes;
            zox_tst_restore_smoke_stage = 4;
        }
        return 0;
    }
    if (zox_tst_restore_smoke_stage == 4) {
        zox_tst_waiting = "the cube upload and camera pass after the restore";
        if (zox_tst_render_smoke_drawn(world)) {
            zox_tst_restore_smoke_ms = get_time_ms() - zox_tst_restore_smoke_ms;
            zox_tst_restore_smoke_stage = 5;
        }
        return 0;
    }
    zox_tst_waiting = "the screen's pixels after";
    zox_tst_restore_smoke_screens[1] = zox_tst_screen(&zox_tst_restore_smoke_size);
    return zox_tst_restore_smoke_screens[1] != NULL;
}

void zox_tst_restore_smoke_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_restore_smoke_stage == 5, "the cube's camera pass never finished");
    const int2 size = zox_tst_restore_smoke_size;
    for (int i = 0; i < 2; i++) {
        byte* screen = zox_tst_restore_smoke_screens[i];
        zox_tst_check(screen, "the screen wasn't read %s the restore", i ? "after" : "before");
        if (screen) {
            const int red = zox_tst_render_smoke_red(screen, size);
            zox_log("[tst] restore_smoke_cube: [%i] red cube pixels %s the restore, view [%ix%i]", red, i ? "after" : "before", size.x, size.y);
            zox_tst_check(red > 20, "the cube isn't drawn %s the restore ([%i] red pixels)", i ? "after" : "before", red);
            zox_tst_look(i ? "restored" : "before", screen, size);
            free(screen);
        }
    }
    zox_log("[tst] restore_smoke_cube: [%.3f] ms from the restore to its first draw", zox_tst_restore_smoke_ms);
}
