// whether any of a 2D picture is on its canvas: not hidden, nor off it (a window behind another's tab, docks/fun/tabs.c)
static byte render_view_seen(ecs* world, entity e, float2 position, int2 size) {
    const entity canvas = zox_get_parent_by_id(world, e, zox_id(Canvas));
    CanvasViewport viewport;
    if (zox_has(e, Invisible) || size.x <= 0 || size.y <= 0) {
        return 0;
    }
    if (!get_canvas_viewport(world, canvas, &viewport)) {
        return 1;
    }
    const int4 bounds = get_element_pointer_bounds(world, &viewport, e, position, size);
    const int2 end = int2_add(viewport.position, viewport.size);
    return bounds.y > viewport.position.x && bounds.x < end.x && bounds.w > viewport.position.y && bounds.z < end.y;
}

// a picture's camera (spawn_render_view) only draws while it's seen: a second drawing of the world costs as much as the first
void render_view_idle_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position2);
    zox_sys_in(LayoutSize);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position2, position);
        zox_sys_i(LayoutSize, size);
        const entity camera = zox_get_link(world, e, CameraLink);
        if (!zox_valid(camera) || ui_is3D(world, e)) {
            continue;
        }
        const byte idle = !render_view_seen(world, e, position->value, size->value);
        if (idle != zox_has(camera, CameraIdle)) {
            zox_set_tag(camera, CameraIdle, idle);
        }
    }
    zox_sys_on_end();
} zoxd_system(render_view_idle_system);
