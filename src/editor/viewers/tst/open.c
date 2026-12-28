// tst: viewer_open, a component's row in the inspector opens its viewer too (no realm, the ui fixture)
//  - a texture's viewer opened by the row at the top, the game's tab picked, then its TextureData row: the same viewer again,
//    no second one
//  - another texture's row: a viewer of its own
//  - both floating, that one over the first: the first texture's row brings its viewer over it
//  - run: bash bsh/tst.sh viewer_open
typedef struct {
    int step;
    entity a, b, window, other;
} viewer_open_test;
static viewer_open_test viewer_open_t;

static entity viewer_open_texture(ecs* world) {
    color pixels[] = { { 200, 40, 40, 255 }, { 40, 200, 40, 255 } };
    const entity e = spawn_texture(world, prefab_texture, (int2) { 2, 1 });
    zox_set_ptr(e, TextureData, ((TextureData) { .length = 2, .value = pixels }));
    return e;
}

static int viewer_open_count(ecs* world, entity canvas) {
    entity_array_d* windows = zox_children_collect(world, canvas, zox_id(TextureUI));
    const int count = windows->size;
    dispose_entity_array_d(windows);
    return count;
}

static byte zox_tst_viewer_open_ready(ecs* world) {
    viewer_open_test* t = &viewer_open_t;
    zox_tst_progress(t->step);
    const entity canvas = t->a ? get_editor_canvas(world) : zox_tst_ui_fixture_canvas(world);
    if (!canvas) {
        return 0;
    }
    switch (t->step) {
        case 0:
            zox_tst_waiting = "the screen fader to fade out";
            if (zox_tst_screen_fading(world)) {
                return 0;
            }
            t->a = viewer_open_texture(world);
            t->b = viewer_open_texture(world);
            zox_defer_begin();
            spawn_inspector(world, canvas, dbg_player, t->a);
            zox_defer_end();
            break;
        case 1:
            zox_tst_waiting = "the row to open it";
            if (!zox_tst_viewer_row(world, canvas, zox_id(TextureData), 0)) {
                return 0;
            }
            zox_tst_click(world, dbg_player, zox_tst_viewer_row(world, canvas, zox_id(TextureData), 0));
            break;
        case 2:
            zox_tst_waiting = "its viewer, a tab over the view";
            t->window = zox_get_child_by_id(world, canvas, zox_id(TextureUI));
            if (!t->window || !zox_tst_viewer_open(world, t->window) || !dock_tab_button(world, canvas, t->window)) {
                return 0;
            }
            zox_tst_click(world, dbg_player, dock_tab_button(world, canvas, 0));
            break;
        case 3:
            zox_tst_waiting = "the game's tab in front of it";
            if (!zox_has(t->window, DockBehind)) {
                return 0;
            }
            zox_tst_click(world, dbg_player, zox_tst_viewer_row(world, canvas, zox_id(TextureData), 1));
            break;
        case 4:
            zox_tst_waiting = "its component's row to bring it back";
            if (zox_has(t->window, DockBehind)) {
                return 0;
            }
            zox_tst_check(viewer_open_count(world, canvas) == 1, "it's open [%i] times", viewer_open_count(world, canvas));
            set_inspector_target(world, get_canvas_inspector(world, canvas), t->b);
            break;
        case 5: {
            zox_tst_waiting = "the other texture's row";
            const entity row = zox_tst_viewer_row(world, canvas, zox_id(TextureData), 1);
            if (!row || zox_getv(row, Target) != t->b) {
                return 0;
            }
            zox_tst_click(world, dbg_player, row);
            break;
        }
        case 6: {
            zox_tst_waiting = "a viewer of its own";
            if (viewer_open_count(world, canvas) != 2 || !(t->other = viewer_find(world, canvas, zox_id(TextureUI), t->b)) ||
                !zox_tst_viewer_open(world, t->other) || !dock_tab_button(world, canvas, t->other)) {
                return 0;
            }
            zox_defer_begin();
            dock_undock(world, t->window);
            dock_undock(world, t->other);
            zox_defer_end();
            break;
        }
        case 7:
            zox_tst_waiting = "both floating";
            if (zox_has(t->window, DockTab) || zox_has(t->other, DockTab)) {
                return 0;
            }
            zox_setv(canvas, WindowToTop, t->other);
            break;
        case 8:
            zox_tst_waiting = "the other's on top";
            if (zox_getv(t->other, WindowLayer) <= zox_getv(t->window, WindowLayer)) {
                return 0;
            }
            set_inspector_target(world, get_canvas_inspector(world, canvas), t->a);
            break;
        case 9: {
            zox_tst_waiting = "the first texture's row";
            const entity row = zox_tst_viewer_row(world, canvas, zox_id(TextureData), 1);
            if (!row || zox_getv(row, Target) != t->a) {
                return 0;
            }
            zox_tst_click(world, dbg_player, row);
            break;
        }
        default:
            zox_tst_waiting = "the first's on top";
            if (zox_getv(t->window, WindowLayer) <= zox_getv(t->other, WindowLayer)) {
                return 0;
            }
            zox_tst_check(viewer_open_count(world, canvas) == 2, "[%i] are open", viewer_open_count(world, canvas));
            return 1;
    }
    t->step++;
    return 0;
}
