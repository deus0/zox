// The scene: the world as it is, seen by a camera flown through it, the game's own view left as it was
//  - opens as a tab over the view, beside the game's
#define scene_start_back 6.0f       // metres behind the game's camera it starts, looking the same way
#define scene_start_up 3.0f
#define scene_start_pitch -0.45f    // looking down at what the game's looks at
#define scene_start_speed 8.0f      // metres a second

static void scene_grid_toggle(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(SceneUI));
    const entity grid = window ? zox_get_child_by_id_recursive(world, window, zox_id(GroundGrid)) : 0;
    if (!grid) {
        return;
    }
    const byte shown = zox_has(grid, Invisible);
    zox_set_tag(grid, Invisible, !shown);
    zox_setv(event.clicked, ActiveState, shown);
    zox_setv(event.clicked, FillColor, shown ? editor_hover_fill : editor_button_fill);
    texture_recolor(world, event.clicked);
}

// a click on it inspects who's there, i.e. an npc: a ray from its camera through the mouse
#define scene_pick_range 128.0f     // metres
static void scene_pick(ecs* world, ClickEventData event) {
    const entity camera = zox_get_link(world, event.clicked, CameraLink), canvas = zox_get_parent_by_id(world, event.clicked, zox_id(Canvas));
    const entity mouse = zox_valid(event.clicker) ? zox_get_child_by_id(world, event.clicker, zox_id(Mouse)) : 0;
    const entity pointer = mouse ? zox_get_child_by_id(world, mouse, zox_id(ZevicePointer)) : 0;
    CanvasViewport viewport;
    if (!pointer || !zox_valid(camera) || !zox_valid(local_terrain) || !get_canvas_viewport(world, canvas, &viewport)) {
        return;
    }
    const int4 bounds = get_element_pointer_bounds(world, &viewport, event.clicked, zox_getv(event.clicked, Position2), zox_getv(event.clicked, LayoutSize));
    const int2 at = zox_getv(pointer, ZevicePointerPosition);
    double3 corners[8];
    calculate_new_frustum(world, camera, 1, corners);
    const Ray ray = camera_point_to_ray_d3(corners, (double2) { (at.x - bounds.x) / (double) int_max(1, bounds.y - bounds.x),
        (at.y - bounds.z) / (double) int_max(1, bounds.w - bounds.z) });
    RaycastVoxelData data = { 0 };
    if (raycast_terrain(world, 0, local_terrain, ray.origin, ray.normal, scene_pick_range, &data) == rayhit_character) {
        inspector_select_target(world, event.clicker, data.chunk);
    }
}

entity spawn_window_scene(ecs* world, entity canvas) {
    const int2 size = int2_half(zox_getv(canvas, LayoutSize));
    const entity3 e3 = spawn_viewer_window(world, canvas, "Scene", float2_half, size, editor_icon_scene);
    zox_add(e3.x, SceneUI);
    float3 position = { 0, scene_start_up, scene_start_back }, euler = { scene_start_pitch, 0, 0 };
    if (zox_valid(main_cameras[0])) {
        const float3 ahead = float4_rotate_float3(zox_getv(main_cameras[0], Rotation3D), (float3) { 0, 0, -1 });
        euler.y = atan2f(-ahead.x, -ahead.z);
        position = float3_add(zox_getv(main_cameras[0], Position3D),
            (float3) { sinf(euler.y) * scene_start_back, scene_start_up, cosf(euler.y) * scene_start_back });
    }
    const entity2 view = spawn_viewer_picture(world, e3.z, size, position, euler);
    zox_add(view.x, Clickable);
    zox_setv(view.x, ClickState, 0);
    zox_setv(view.x, Clicker, 0);
    zox_setv(view.x, ClickEvent, &scene_pick);
    zox_add(view.y, SceneCamera);
    zox_setv(view.y, FlySpeed, scene_start_speed);
    spawn_ground_grid(world, view.y, (ground_grid) { editor_grid_line, editor_axis_x, editor_axis_z });
    const entity button = spawn_viewer_button(world, e3.y, "g", editor_hover_fill, (ClickEvent) { scene_grid_toggle });
    zox_add(button, SceneGridButton);
    zox_setv(button, ActiveState, 1);
    return e3.x;
}
