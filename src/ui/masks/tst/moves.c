// tst: mask_moves, a mask moved each frame has what's in it and its clip with it that frame, and isn't Dirty
//  - a list's Dirty builds its rows again: a moved files window built its own every frame
//  - bare: a canvas, a mask and a row in it, even sizes at whole pixels, so nothing rounds
static entity zox_tst_mmoves_mask;
static int zox_tst_mmoves_dirtied;

static void zox_tst_mmoves_dirty(iter* it) {
    for (int i = 0; i < it->count; i++) {
        zox_tst_mmoves_dirtied += it->entities[i] == zox_tst_mmoves_mask;
    }
}

static entity zox_tst_mmoves_element(ecs* world, entity parent, int2 size) {
    const entity e = zox_new();
    zox_setv(e, LayoutPosition, int2_zero);
    zox_setv(e, LayoutSize, size);
    zox_setv(e, Anchor, float2_half);
    zox_setv(e, LocalPosition2, float2_zero);
    zox_setv(e, Position2, float2_zero);
    zox_set_parent(world, e, parent);
    return e;
}

static byte zox_tst_mask_moves_ready(ecs* world) {
    static const int2 size = { 640, 400 }, step = { 8, -6 };
    static entity canvas, row;
    static int moves;
    const entity mask = zox_tst_mmoves_mask;
    zox_tst_progress(moves);
    if (!canvas) {
        zox_on_add(zox_tst_mmoves_dirty, [none] core.Dirty, [none] masks.Mask);
        canvas = zox_new();
        zox_add(canvas, Canvas);
        zox_setv(canvas, LayoutSize, size);
        zox_setv(canvas, Position2, float2_zero);
        zox_tst_mmoves_mask = zox_tst_mmoves_element(world, canvas, (int2) { 160, 120 });
        zox_add(zox_tst_mmoves_mask, Mask);
        row = zox_tst_mmoves_element(world, zox_tst_mmoves_mask, (int2) { 100, 20 });
        return 0;
    }
    if (moves) {
        const int2 at = { step.x * moves, step.y * moves };
        const float2 want = { at.x / (float) size.y, at.y / (float) size.y };     // Position2 is of the canvas's height
        const float2 to_mask = float2_sub(zox_getv(mask, Position2), want), to_row = float2_sub(zox_getv(row, Position2), want);
        const int4 rect = { 320 + at.x - 80, 320 + at.x + 80, 200 + at.y - 60, 200 + at.y + 60 };
        const int4* clip = get_layout_clip(world, row);
        zox_tst_check(float2_length(to_mask) < 0.0001f, "move [%i]: the mask is [%.2f] pixels off", moves, float2_length(to_mask) * size.y);
        zox_tst_check(float2_length(to_row) < 0.0001f, "move [%i]: its row is [%.2f] pixels off", moves, float2_length(to_row) * size.y);
        zox_tst_check(clip && int4_equals(*clip, rect), "move [%i]: its row's clip isn't where it is", moves);
    }
    if (moves == 5) {
        zox_tst_check(!zox_tst_mmoves_dirtied, "moved, the mask was Dirty [%i] times", zox_tst_mmoves_dirtied);
        zox_delete(canvas);
        return 1;
    }
    moves++;
    zox_setv(mask, LayoutPosition, ((int2) { step.x * moves, step.y * moves }));
    return 0;
}
