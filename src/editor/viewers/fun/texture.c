// the zoom it opens at, all of it in view: as much again to zoom out, six times as large to zoom in (pan_zooms)
#define texture_view_zoom 0.5f
#define texture_view_margin 8       // pixels round it then

// a texture's size at zoom 1: at the zoom it opens at as large as fits, whole screen pixels to one of its own, or a whole
//  number of its own to a screen one
static int2 texture_view_size(int2 texture, int2 room) {
    const float fit = fminf(room.x / (float) texture.x, room.y / (float) texture.y);
    const float pixels = (fit >= 1 ? floorf(fit) : 1 / ceilf(1 / fit)) / texture_view_zoom;
    return (int2) { int_max(1, (int) roundf(texture.x * pixels)), int_max(1, (int) roundf(texture.y * pixels)) };
}

// fits its picture, and the checkerboard it's on, in the room there is
static void texture_view_fit(ecs* world, entity view, int2 room) {
    const entity back = zox_get_child_by_id(world, view, zox_id(PanBase));
    const entity picture = back ? zox_get_child_by_id(world, back, zox_id(PanBase)) : 0;
    if (!picture || room.x <= 2 * texture_view_margin || room.y <= 2 * texture_view_margin) {
        return;
    }
    const int2 size = texture_view_size(zox_getv(picture, TextureSize),
        (int2) { room.x - 2 * texture_view_margin, room.y - 2 * texture_view_margin });
    const int4 base = { 0, 0, size.x, size.y };
    if (!int4_equals(zox_getv(picture, PanBase), base)) {
        zox_setm(back, PanBase, base);
        zox_setm(picture, PanBase, base);
        pan_view_apply(world, view);
    }
}
