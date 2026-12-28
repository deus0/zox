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
    zox_add(view.y, SceneCamera);
    zox_setv(view.y, FlySpeed, scene_start_speed);
    spawn_ground_grid(world, view.y, (ground_grid) { editor_grid_line, editor_axis_x, editor_axis_z });
    const entity button = spawn_button(world, prefab_clickable, e3.y, "g", int2_zero, (int2) { 20, 20 },
        (float2) { 1, 0.5f }, zox_alignment_centre, 12, byte2_single(0), editor_hover_fill, editor_button_outline,
        editor_color_font, editor_color_fonto).x;
    zox_add(button, HeaderButton);
    zox_add(button, SceneGridButton);
    zox_setv(button, ActiveState, 1);
    zox_setv(button, ClickEvent, scene_grid_toggle);
    return e3.x;
}
