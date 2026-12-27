// tst: canvas_quad, the quad an element is drawn as is its share of its canvas: made again as it's dirtied, its own size changed or
//  only its canvas's. A system run on bare elements
static void zox_tst_canvas_quad_check(ecs* world) {
    const entity canvas = zox_new(), e = zox_new();
    zox_add(canvas, Canvas);
    zox_set_parent(world, e, canvas);
    zox_setv(e, MeshAlignment, zox_alignment_centre);
    zox_set(e, MeshVertices2D, { 0, NULL });
    const int2 canvases[] = { { 440, 300 }, { 300, 440 }, { 300, 440 } }, sizes[] = { { 44, 30 }, { 44, 30 }, { 300, 440 } };
    for (byte i = 0; i < 3; i++) {
        zox_setv(canvas, LayoutSize, canvases[i]);
        zox_setv(e, LayoutSize, sizes[i]);
        zox_add(e, LayoutSizeDirty);
        zox_remove(e, MeshDirty);
        zox_run(world, zox_id(layout_mesh_update_system));
        const MeshVertices2D* quad = zox_get(e, MeshVertices2D);
        float2 least = float2_zero, most = float2_zero;     // it's round its middle
        for (int j = 0; j < quad->length; j++) {
            least = (float2) { fminf(least.x, quad->value[j].x), fminf(least.y, quad->value[j].y) };
            most = (float2) { fmaxf(most.x, quad->value[j].x), fmaxf(most.y, quad->value[j].y) };
        }
        const float width = (most.x - least.x) * canvases[i].y, height = (most.y - least.y) * canvases[i].y;
        zox_tst_check(fabsf(width - sizes[i].x) < 0.1f && fabsf(height - sizes[i].y) < 0.1f,
            "on [%ix%i] it's drawn [%.1f %.1f] pixels, not [%i %i]", canvases[i].x, canvases[i].y, width, height, sizes[i].x, sizes[i].y);
        zox_tst_check(zox_has(e, MeshDirty), "its new quad isn't sent to the gpu");
    }
    zox_delete(canvas);
}
