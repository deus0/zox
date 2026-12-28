// tst: window_middle, a window dropped on the tabs over the view fills it as one of them (docks/fun/tabs.c), by the mouse
//  - the game's tab picked it waits off the canvas, its own picked it's back; undocked it floats and its tab goes
//  - run: bash bsh/tst.sh window_middle
static byte zox_tst_middle_ready(ecs* world) {
    static int step;
    static entity canvas, panel, window, header;
    static int2 at, drop;
    zox_tst_step(1.0 / 60);
    zox_tst_progress(step);
    canvas = canvas ? canvas : zox_tst_ui_fixture_canvas(world);
    if (!canvas || zox_has(canvas, Dirty)) {
        return 0;
    }
    const int2 size = zox_getv(canvas, LayoutSize);
    const int2 room = { size.x, size.y - dock_tabs_height };
    switch (step) {
        case 0:
            panel = zox_tst_tabs_spawn(world, canvas, "Panel", canvas);
            window = zox_tst_spawn_dock_window(world, canvas, "Middle", float2_half, (int2) { 180, 120 });
            break;
        case 1:
            zox_tst_waiting = "the window to open";
            header = zox_get_link(world, window, DockDragLink);
            if (zox_getv(window, LocalScale1) != 1 || !zox_tst_ui_pointer_position(world, canvas, dock_tab_button(world, canvas, 0), &drop)) {
                return 0;
            }
            zox_setv(canvas, WindowToTop, window);
            dock_tab_select(world, canvas, 0);      // the panel's over it
            break;
        case 2:
            if (!zox_has(panel, Invisible) || !zox_tst_ui_pointer_position(world, canvas, header, &at)) {
                return 0;
            }
            zox_tst_mouse(at, 0);
            zox_tst_waiting = "the pointer on its header";
            if (zox_tst_mouse_target(world, dbg_player) != header) {
                return 0;
            }
            zox_tst_mouse(at, 1);
            break;
        case 3:
            zox_tst_waiting = "the drag to start";
            if (!zox_getv(header, DraggableState)) {
                return 0;
            }
            zox_tst_mouse(drop, 1);
            break;
        case 4: {
            zox_tst_waiting = "the preview on the tabs";
            const entity preview = zox_get_child_by_id(world, canvas, zox_id(DockPreview));
            if (!preview || zox_has(preview, Invisible)) {
                return 0;
            }
            zox_tst_check(int2_equals(zox_getv(preview, LayoutSize), ((int2) { size.x, dock_tabs_height })), "the preview isn't the tabs' size");
            zox_tst_mouse(drop, 0);
            break;
        }
        case 5:
            zox_tst_waiting = "the window filling the view, its tab picked";
            if (!int2_equals(zox_getv(window, LayoutSize), room) || zox_has(window, DockBehind) || !zox_has(panel, Invisible) ||
                zox_get_link(world, dock_tabs_strip(world, canvas), ActiveLink) != dock_tab_button(world, canvas, window)) {
                return 0;
            }
            zox_tst_check(!zox_has(header, Dragable), "its header drags it");
            zox_tst_click(world, dbg_player, dock_tab_button(world, canvas, 0));
            break;
        case 6:
            zox_tst_waiting = "it off the canvas, the game's tab picked";
            if (zox_getv(window, LayoutPosition).y < size.y) {
                return 0;
            }
            zox_tst_click(world, dbg_player, dock_tab_button(world, canvas, window));
            break;
        case 7:
            zox_tst_waiting = "it back";
            if (zox_getv(window, LayoutPosition).y != -dock_tabs_height / 2) {
                return 0;
            }
            zox_defer_begin();
            dock_undock(world, window);
            zox_defer_end();
            break;
        default:
            zox_tst_waiting = "it floating, the panel shown in its place";
            if (zox_has(window, Docked) || dock_tab_button(world, canvas, window) || zox_has(panel, Invisible) || !zox_has(header, Dragable)) {
                return 0;
            }
            zox_tst_check(int2_equals(zox_getv(window, LayoutPosition), int2_zero), "it doesn't float in the middle");
            return 1;
    }
    step++;
    return 0;
}
