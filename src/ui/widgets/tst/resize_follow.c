// tst: resize_follow, a panel dragged a size a frame: what's in it ends at its last size, by either rule of a panel's contents
//  - it fills it (AnchorSize), one filling that too, or it's scaled to fit (ScaleToFit: a mirror, an id card)
//  - each its layout, the quad it's drawn as and its texture (FixToLayout), once nothing's left to lay out
//  - bare elements, the frame's own systems
#define zox_tst_rf_count 5

static entity zox_tst_rf_element(ecs* world, entity parent, int2 size) {
    const entity e = zox_new();
    zox_setv(e, LayoutPosition, int2_zero);
    zox_setv(e, LayoutSize, size);
    zox_setv(e, TextureSize, size);
    zox_add(e, FixToLayout);
    zox_setv(e, MeshAlignment, zox_alignment_centre);
    zox_set(e, MeshVertices2D, { 0, NULL });
    zox_set_parent(world, e, parent);
    zox_add(e, LayoutSizeDirty);
    return e;
}

static byte zox_tst_resize_follow_ready(ecs* world) {
    static const int2 made = { 160, 120 }, dragged[] = { { 150, 118 }, { 131, 104 }, { 120, 97 }, { 240, 180 }, { 80, 60 } };
    static const char* names[] = { "the filled panel", "what fills it", "what fills that", "the fitted panel", "what's fitted in it" };
    static entity canvas, es[zox_tst_rf_count];
    static byte step;
    zox_tst_progress(step);
    if (!canvas) {
        canvas = zox_new();
        zox_add(canvas, Canvas);
        zox_setv(canvas, LayoutSize, ((int2) { 640, 400 }));
        es[0] = zox_tst_rf_element(world, canvas, made);
        es[1] = zox_tst_rf_element(world, es[0], made);
        es[2] = zox_tst_rf_element(world, es[1], made);
        zox_setv(es[1], AnchorSize, float2_one);
        zox_setv(es[2], AnchorSize, ((float2) { 0.5f, 1 }));
        es[3] = zox_tst_rf_element(world, canvas, made);
        es[4] = zox_tst_rf_element(world, es[3], int2_single(100));
        scale_to_fit_add(world, es[3], made);
        return 0;
    }
    if (step < sizeof(dragged) / sizeof(*dragged)) {
        for (byte i = 0; i < 4; i += 3) {
            zox_setv(es[i], LayoutSize, dragged[step]);
            zox_add(es[i], LayoutSizeDirty);
        }
        step++;
        return 0;
    }
    zox_tst_waiting = "everything laid out";
    for (byte i = 0; i < zox_tst_rf_count; i++) {
        if (zox_has(es[i], LayoutSizeDirty) || zox_has(es[i], LayoutSizeUpdate)) {
            return 0;
        }
    }
    const int2 wants[] = { { 80, 60 }, { 80, 60 }, { 40, 60 }, { 80, 60 }, { 50, 50 } };
    for (byte i = 0; i < zox_tst_rf_count; i++) {
        const int2 layout = zox_getv(es[i], LayoutSize), texture = zox_getv(es[i], TextureSize);
        const MeshVertices2D* quad = zox_get(es[i], MeshVertices2D);
        float2 most = float2_zero;      // it's round its middle
        for (int j = 0; j < quad->length; j++) {
            most = (float2) { fmaxf(most.x, quad->value[j].x), fmaxf(most.y, quad->value[j].y) };
        }
        const int2 drawn = { (int) roundf(most.x * 2 * 400), (int) roundf(most.y * 2 * 400) };
        zox_tst_check(int2_equals(layout, wants[i]) && int2_equals(texture, wants[i]) && int2_equals(drawn, wants[i]),
            "%s wants [%ix%i]: laid out [%ix%i], its texture [%ix%i], drawn [%ix%i]", names[i], wants[i].x, wants[i].y,
            layout.x, layout.y, texture.x, texture.y, drawn.x, drawn.y);
    }
    zox_delete(canvas);
    return 1;
}
