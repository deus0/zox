// tst: layout_stretch, layout_anchors and layout_dirty, the steps of laying out, each run once on bare elements

static entity zox_tst_layout_element(ecs* world, entity parent, int2 size) {
    const entity e = zox_new();
    zox_setv(e, LayoutSize, size);
    if (parent) {
        zox_set_parent(world, e, parent);
    }
    return e;
}

// what fills its parent (AnchorSize) takes its size and is dirty again, so its quad is made at it; not if it has it already
static void zox_tst_layout_stretch_check(ecs* world) {
    const entity parent = zox_tst_layout_element(world, 0, (int2) { 300, 440 });
    const entity whole = zox_tst_layout_element(world, parent, (int2) { 440, 300 });
    const entity half = zox_tst_layout_element(world, parent, (int2) { 440, 300 });
    const entity plain = zox_tst_layout_element(world, parent, (int2) { 20, 10 });
    const entity inside = zox_tst_layout_element(world, whole, (int2) { 440, 300 });
    zox_setv(whole, AnchorSize, float2_one);
    zox_setv(half, AnchorSize, ((float2) { 0.5f, 1 }));
    zox_setv(inside, AnchorSize, float2_one);
    const entity all[] = { whole, half, plain };
    for (byte i = 0; i < 3; i++) {
        zox_add(all[i], LayoutSizeUpdate);
    }
    zox_run(world, zox_id(anchor_size_system));
    const int2 sizes[] = { { 300, 440 }, { 150, 440 }, { 20, 10 } };
    for (byte i = 0; i < 3; i++) {
        const int2 size = zox_getv(all[i], LayoutSize);
        zox_tst_check(int2_equals(size, sizes[i]), "element [%i] is [%ix%i], not [%ix%i]", i, size.x, size.y, sizes[i].x, sizes[i].y);
        zox_tst_check(zox_has(all[i], LayoutSizeDirty) == (i < 2), "element [%i] was dirtied [%i]", i, zox_has(all[i], LayoutSizeDirty));
        zox_remove(all[i], LayoutSizeDirty);
    }
    zox_run(world, zox_id(anchor_size_system));
    zox_tst_check(!zox_has(whole, LayoutSizeDirty), "it's dirtied with the size it had");
    zox_run(world, zox_id(anchor_size_children_system));
    zox_tst_check(int2_equals(zox_getv(inside, LayoutSize), sizes[0]) && zox_has(inside, LayoutSizeDirty),
        "what fills it is [%ix%i]", zox_getv(inside, LayoutSize).x, zox_getv(inside, LayoutSize).y);
    zox_delete(parent);
}

// in a corner, or the middle, of its canvas: there still once the canvas is turned
static void zox_tst_layout_anchors_check(ecs* world) {
    const float2 anchors[] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 1 }, { 0.5f, 0.5f } };
    const int2 canvas_sizes[] = { { 440, 300 }, { 300, 440 } };
    const entity canvas = zox_tst_layout_element(world, 0, canvas_sizes[0]);
    zox_add(canvas, Canvas);
    entity elements[5];
    for (byte i = 0; i < 5; i++) {
        elements[i] = zox_tst_layout_element(world, canvas, (int2) { 20, 10 });
        // 30 pixels in from its corner
        zox_setv(elements[i], LayoutPosition, ((int2) { (int) (30 - 60 * anchors[i].x), (int) (30 - 60 * anchors[i].y) }));
        zox_setv(elements[i], Anchor, anchors[i]);
        zox_setv(elements[i], LocalPosition2, float2_zero);
    }
    for (byte turn = 0; turn < 2; turn++) {
        const int2 size = canvas_sizes[turn];
        zox_setv(canvas, LayoutSize, size);
        zox_run(world, zox_id(layout_system));
        for (byte i = 0; i < 5; i++) {
            const float2 at = zox_getv(elements[i], LocalPosition2);     // in canvas heights off its middle
            const float x = (at.x * size.y) + size.x / 2, y = (at.y * size.y) + size.y / 2;
            const float to_x = size.x * anchors[i].x + 30 - 60 * anchors[i].x, to_y = size.y * anchors[i].y + 30 - 60 * anchors[i].y;
            zox_tst_check(fabsf(x - to_x) < 0.1f && fabsf(y - to_y) < 0.1f,
                "on [%ix%i] the one at [%.1f %.1f] is at pixel [%.1f %.1f], not [%.0f %.0f]", size.x, size.y, anchors[i].x, anchors[i].y, x, y, to_x, to_y);
        }
    }
    zox_delete(canvas);
}

// a size changed: Dirty a frame, Update the next, then neither; changed again while Update it's Dirty and Update once more
static void zox_tst_layout_dirty_check(ecs* world) {
    const entity e = zox_tst_layout_element(world, 0, int2_zero);
    zox_add(e, LayoutSizeDirty);
    const byte again[] = { 0, 1, 0, 0 }, updates[] = { 1, 1, 0, 0 };
    for (byte frame = 0; frame < 4; frame++) {
        if (again[frame]) {
            zox_add(e, LayoutSizeDirty);
        }
        // both in one phase, no merge between
        zox_run(world, zox_id(LayoutSize_update_system));
        zox_run(world, zox_id(LayoutSize_dirty_system));
        const byte update = zox_has(e, LayoutSizeUpdate);
        zox_tst_check(!zox_has(e, LayoutSizeDirty), "after frame [%i] it's still dirty", frame);
        zox_tst_check(update == updates[frame], "after frame [%i] its update is [%i]", frame, update);
    }
    zox_delete(e);
}

// one shifted (LayoutShift, ui_slide_in's) is so many pixels up off its place, back on it at 0
static void zox_tst_layout_shift_check(ecs* world) {
    const entity canvas = zox_tst_layout_element(world, 0, (int2) { 440, 300 }), e = zox_tst_layout_element(world, canvas, (int2) { 20, 10 });
    zox_add(canvas, Canvas);
    zox_setv(e, LayoutPosition, ((int2) { 30, 40 }));
    zox_setv(e, Anchor, float2_half);
    zox_setv(e, LocalPosition2, float2_zero);
    zox_run(world, zox_id(layout_system));
    const float2 place = zox_getv(e, LocalPosition2);
    zox_setv(e, LayoutShift, -150);
    zox_run(world, zox_id(layout_system));
    const float2 shifted = zox_getv(e, LocalPosition2);
    zox_tst_check(shifted.x == place.x && fabsf(shifted.y - place.y + 0.5f) < 0.001f, "it's [%f] up, half its canvas down is -0.5", shifted.y - place.y);
    zox_setv(e, LayoutShift, 0);
    zox_run(world, zox_id(layout_system));
    zox_tst_check(zox_getv(e, LocalPosition2).y == place.y, "it isn't back on its place");
    zox_delete(canvas);
}
