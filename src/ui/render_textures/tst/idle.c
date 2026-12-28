// tst: render_view_idle, a picture's camera draws only while the picture's seen (sys/idle.c): a bare one on the ui fixture
//  - idle (CameraIdle, what the cameras' render system skips) off its canvas and hidden, not once it's back; gone with it
//  - run: bash bsh/tst.sh render_view_idle
static byte zox_tst_render_view_idle_ready(ecs* world) {
    static const char* names[] = { "drawing on the canvas", "idle off it", "drawing back on it", "idle hidden", "drawing shown again", "gone with it" };
    static int step;
    static entity2 view;
    const entity canvas = step ? zox_get_link(world, dbg_player, CanvasLink) : zox_tst_ui_fixture_canvas(world);
    if (!canvas) {
        return 0;
    }
    const int2 size = zox_getv(canvas, LayoutSize);
    if (view.x) {
        zox_tst_waiting = names[step];
        if (step == 5 ? zox_valid(view.y) : (!zox_valid(view.y) || !zox_getv(view.x, LayoutSize).x || zox_has(view.y, CameraIdle) != step % 2)) {
            return 0;
        }
        if (++step == 6) {
            return 1;
        }
    }
    zox_tst_progress(step);
    zox_defer_begin();
    if (step == 0) {
        view = spawn_render_view(world, canvas, float2_half, int2_zero, int2_half(size), float3_zero, quaternion_identity, 1);
    } else if (step < 3) {
        zox_setv(view.x, LayoutPosition, ((int2) { 0, step == 1 ? size.y * 2 : 0 }));
        zox_add(view.x, LayoutSizeDirty);
    } else if (step < 5) {
        zox_set_tag(view.x, Invisible, step == 3);
    } else {
        zox_delete(view.x);
    }
    zox_defer_end();
    return 0;
}

static void zox_tsts_render_view_idle(void) {
    zox_tst_add("render_view_idle", zox_tst_render_view_idle_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_ui_set_app("render_view_idle");
    zox_tst_set_manual("render_view_idle");
}
