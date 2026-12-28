void toggle_scene(ecs* world) {
    const entity canvas = get_editor_canvas(world);
    if (!canvas) {
        return;
    }
    const entity window = zox_get_child_by_id(world, canvas, zox_id(SceneUI));
    if (window) {
        dock_close(world, canvas, window);
    } else {
        spawn_window_scene(world, canvas);
    }
    play_editor_toggle_sound(world, !window);
}
