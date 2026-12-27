// tst: canvas_stretch, a phone turned: what fills its canvas (the fade over the screen, AnchorSize) is drawn at the canvas's new size
//  - bare: an app with a size, a canvas on it and the fade, the frame's own systems and events laying them out. Each of their
//    steps by itself: layout_stretch, layout_dirty, canvas_quad
//  - turned one way and back, and turned again a frame after
static byte zox_tst_canvas_stretch_ready(ecs* world) {
    static const int2 sizes[] = { { 440, 300 }, { 300, 440 }, { 440, 300 }, { 300, 440 } };
    static entity app, canvas, overlay;
    static int turn;
    static byte turned;
    zox_tst_progress(turn * 2 + turned);
    if (!app) {
        app = zox_new();
        zox_add(app, App);
        zox_setv(app, WindowSize, sizes[1]);
        canvas = zox_new();
        zox_add(canvas, Canvas);
        zox_setv(canvas, LayoutSize, sizes[1]);
        zox_setv(canvas, LayoutPosition, int2_half(sizes[1]));
        zox_setv(canvas, ScreenToCanvas, ((float4) { 1, 1, 0, 0 }));
        zox_link(world, canvas, AppLink, app);
        overlay = spawn_canvas_overlay(world, prefab_canvas_overlay, canvas, sizes[1]);
        return 0;
    }
    if (!turned) {
        zox_setv(app, WindowSize, sizes[turn]);
        zox_add(app, WindowSizeDirty);
        turned = turn != 2;     // the third is turned again at once
        turn += turn == 2;
        return 0;
    }
    const int2 size = sizes[turn];
    zox_tst_waiting = "the fade laid out on the turned canvas";
    if (!int2_equals(zox_getv(canvas, LayoutSize), size) || zox_has(overlay, LayoutSizeDirty) || zox_has(overlay, LayoutSizeUpdate)) {
        return 0;
    }
    const int2 layout = zox_getv(overlay, LayoutSize);
    const MeshVertices2D* quad = zox_get(overlay, MeshVertices2D);
    float2 least = float2_zero, most = float2_zero;     // it's round its middle
    for (int i = 0; i < quad->length; i++) {
        least = (float2) { fminf(least.x, quad->value[i].x), fminf(least.y, quad->value[i].y) };
        most = (float2) { fmaxf(most.x, quad->value[i].x), fmaxf(most.y, quad->value[i].y) };
    }
    const float width = (most.x - least.x) * size.y / size.x, height = most.y - least.y;
    zox_tst_check(int2_equals(layout, size), "turned to [%ix%i], it's laid out at [%ix%i]", size.x, size.y, layout.x, layout.y);
    zox_tst_check(fabsf(height - 1) < 0.01f && fabsf(width - 1) < 0.01f,
        "turned to [%ix%i], it's drawn [%.2f] of its height and [%.2f] of its width", size.x, size.y, height, width);
    turned = 0;
    if (++turn < (int) (sizeof(sizes) / sizeof(*sizes))) {
        return 0;
    }
    zox_delete(canvas);
    zox_delete(app);
    return 1;
}
