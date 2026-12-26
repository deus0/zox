// tst: slider_whole, a whole number slider's handle is only ever on a point, its value that number (fun/slide.c)
//  - bare handles, their drag's systems run by hand: 1 to 6 on a track of 200, a point each 40 pixels
//  - dragged a pixel a frame from 4's: it stays there 19 frames, on 5's by the 21st, told 4s then a 5, let go on it
//  - a float one dragged with it follows each pixel
//  - run: bash bsh/tst.sh slider_whole
static float zox_tst_slider_whole_value;

static void zox_tst_slider_whole_slid(ecs* world, const SlideEventData* event) {
    if (zox_has(event->dragged, SlideWhole)) {
        zox_tst_slider_whole_value = event->value;
    }
}

static entity zox_tst_slider_whole_handle(ecs* world, byte whole) {
    const entity e = zox_new();
    zox_setv(e, DraggableState, 1);
    zox_setv(e, DraggingDelta, ((int2) { 1, 0 }));
    zox_setv(e, SlideBounds, ((float2) { 1, 6 }));
    zox_setv(e, LayoutConstraints, ((int4) { -100, 100, 0, 0 }));
    zox_setv(e, LayoutPosition, ((int2) { 20, 0 }));
    zox_setv(e, SlideEvent, zox_tst_slider_whole_slid);
    if (whole) {
        zox_setv(e, SlideWhole, 0);
    }
    return e;
}

static void zox_tst_slider_whole_check(ecs* world) {
    const entity handle = zox_tst_slider_whole_handle(world, 1);
    const entity smooth = zox_tst_slider_whole_handle(world, 0);
    for (int moved = 1; moved <= 21; moved++) {
        zox_run(world, zox_id(element_drag_system));
        zox_run(world, zox_id(slide_event_system));
        const int at = zox_getv(handle, LayoutPosition).x;
        if (moved != 20) {      // half way
            zox_tst_check(at == (moved < 20 ? 20 : 60) && zox_tst_slider_whole_value == (moved < 20 ? 4 : 5),
                "dragged [%i] pixels from 4 it's at [%i], its value [%f]", moved, at, zox_tst_slider_whole_value);
        }
        zox_tst_check(zox_getv(smooth, LayoutPosition).x == 20 + moved, "the float one is at [%i] after [%i] pixels",
            zox_getv(smooth, LayoutPosition).x, moved);
    }
    zox_setv(handle, DraggableState, 0);
    zox_run(world, zox_id(element_drag_system));
    zox_tst_check(zox_getv(handle, LayoutPosition).x == 60 && !zox_getv(handle, SlideWhole),
        "let go it's at [%i], [%i] past its point", zox_getv(handle, LayoutPosition).x, zox_getv(handle, SlideWhole));
    zox_delete(handle);
    zox_delete(smooth);
}
