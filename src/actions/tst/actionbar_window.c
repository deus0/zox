// tst: actionbar_window, the actionbar's window is one row of its ten slots whatever the canvas (ins/actionbar.c)
//  - a bare canvas narrower than ten frames, a bare character with an actionbar of ten slots, the window spawned on it
//  - the grid is ten by one, the window no wider than the canvas (the frames shrink to fit)
static void zox_tst_actionbar_window_check(ecs* world) {
    const entity player = zox_new(), canvas = zox_new(), character = zox_new(), bar = zox_new();
    const int2 canvas_size = { (default_frame_size / 4) * ui_scale * 8, 600 };
    zox_setv(canvas, LayoutSize, canvas_size);
    zox_setv(character, ActionIndex, 0);
    zox_add(bar, Actionbar);
    zox_set_parent(world, bar, character);
    for (byte i = 0; i < 10; i++) {
        const entity slot = zox_new();
        zox_add(slot, Slot);
        zox_set_parent(world, slot, bar);
    }
    zox_set_link(world, player, CanvasLink, canvas);
    zox_set_link(world, player, CharacterLink, character);
    const entity window = spawn_menu_actions(world, player);
    zox_tst_check(zox_valid(window), "no actionbar window");
    const entity grid = get_window_grid(world, window);
    zox_tst_check(zox_valid(grid) && zox_getv(grid, GridSize).x == 10 && zox_getv(grid, GridSize).y == 1,
        "the actionbar's grid isn't ten by one");
    zox_tst_check(zox_getv(window, LayoutSize).x <= canvas_size.x, "the actionbar window is [%i] wide on a canvas [%i] wide",
        zox_getv(window, LayoutSize).x, canvas_size.x);
}
