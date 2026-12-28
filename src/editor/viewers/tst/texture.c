// tst: texture_view, a texture opened in its viewer from the inspector's row for it (no realm, the ui fixture)
//  - 4 by 2 pixels, one see through: fitted whole in its window, a pixel of it a square of the screen's, its colour; the
//    see through one the checkerboard behind it
//  - the wheel makes it larger, the right button held drags it with the mouse
//  - run: bash bsh/tst.sh texture_view
typedef struct {
    int step, side;
    entity source, window, picture;
    int2 at, size, from;
} texture_test;
static texture_test texture_t;
static const color texture_test_colors[] = { { 200, 40, 40, 255 }, { 40, 200, 40, 255 }, { 40, 40, 200, 255 }, { 200, 200, 40, 255 } };

// the middle of its pixel x, y on the screen
static int2 texture_test_point(int x, int y) {
    const int side = texture_t.side;
    return int2_add(texture_t.at, (int2) { (2 * x - 3) * side / 2, (2 * y - 1) * side / 2 });
}

static void texture_test_check(void) {
    const int2 size = zox_tst_viewer_size;
    const byte* pixels = zox_tst_viewer_shots[0];
    zox_tst_check(pixels != NULL, "no screen read of it");
    for (int x = 0; pixels && x < 4; x++) {
        const int off = texture_t.side / 2 - 3;    // near a corner: sharp to its edge
        const int2 corner = int2_add(texture_test_point(x, 0), (int2) { off, -off });
        zox_tst_check(zox_tst_ui_pixel_is(pixels, size, corner, texture_test_colors[x]), "its pixel [%i 0] isn't its colour to its corner", x);
    }
    const int2 clear = texture_test_point(3, 1);
    int back = 0, front = 0;
    for (int i = -texture_t.side / 2 + 2; pixels && i < texture_t.side / 2 - 2; i++) {
        back += zox_tst_ui_pixel_is(pixels, size, (int2) { clear.x + i, clear.y }, editor_button_fill);
        front += zox_tst_ui_pixel_is(pixels, size, (int2) { clear.x + i, clear.y }, editor_button_outline);
    }
    zox_tst_check(back + front > texture_t.side - 8, "the see through pixel isn't the checkerboard, [%i] of [%i]", back + front, texture_t.side);
}

static byte zox_tst_texture_view_ready(ecs* world) {
    texture_test* t = &texture_t;
    zox_tst_progress(t->step);
    const entity canvas = t->source ? get_editor_canvas(world) : zox_tst_ui_fixture_canvas(world);
    if (!canvas) {
        return 0;
    }
    switch (t->step) {
        case 0: {
            zox_tst_waiting = "the screen fader to fade out";
            if (zox_tst_screen_fading(world)) {
                return 0;
            }
            TextureData pixels = { 0 };
            initialize_TextureData(&pixels, 8);
            for (int i = 0; i < 8; i++) {
                pixels.value[i] = i == 7 ? empty_color : texture_test_colors[i % 4];
            }
            t->source = spawn_texture(world, prefab_texture, (int2) { 4, 2 });
            zox_set_ptr(t->source, TextureData, pixels);
            dispose_TextureData(&pixels);
            zox_defer_begin();
            spawn_inspector(world, canvas, dbg_player, t->source);
            zox_defer_end();
            break;
        }
        case 1: {
            zox_tst_waiting = "the inspector's row to open it";
            const entity row = zox_tst_viewer_row(world, canvas, zox_id(TextureData), 0);
            if (!row) {
                return 0;
            }
            zox_tst_click(world, dbg_player, row);
            break;
        }
        case 2:
            zox_tst_waiting = "its picture fitted in the view";
            t->window = zox_get_child_by_id(world, canvas, zox_id(TextureUI));
            t->picture = t->window ? zox_get_child_by_id_recursive(world, t->window, zox_id(TextureView)) : 0;
            t->picture = t->picture ? zox_get_child_by_id(world, t->picture, zox_id(PanBase)) : 0;
            t->picture = t->picture ? zox_get_child_by_id(world, t->picture, zox_id(PanBase)) : 0;
            if (!t->picture || !zox_tst_viewer_open(world, t->window) || !zox_getv(t->picture, TextureGPULink) ||
                zox_getv(t->picture, LayoutSize).x < zox_getv(canvas, LayoutSize).x / 4 ||
                !zox_tst_ui_pointer_position(world, canvas, t->picture, &t->at)) {
                return 0;
            }
            t->size = zox_getv(t->picture, LayoutSize);
            t->side = t->size.x / 4;
            zox_tst_check(t->size.x % 4 == 0 && t->size.y == 2 * t->side, "its pixels aren't square, 4x2 at [%ix%i]", t->size.x, t->size.y);
            zox_tst_mouse_right(int2_add(t->at, (int2) { 2, 2 }), 0);
            break;
        case 3:
            if (!zox_tst_viewer_shot(0)) {
                return 0;
            }
            break;
        case 4:
            texture_test_check();
            zox_mouse_fake_wheel = (int2) { 0, 1 };
            break;
        case 5:
            zox_tst_waiting = "the wheel to make it larger";
            zox_mouse_fake_wheel = int2_zero;
            if (zox_getv(t->picture, LayoutSize).x <= t->size.x) {
                return 0;
            }
            zox_tst_mouse_right(int2_add(t->at, (int2) { 2, 2 }), 1);
            break;
        case 6:
            zox_tst_waiting = "the right button to hold it";
            if (!zox_valid(zox_get_link(world, zox_get_child_by_id_recursive(world, t->window, zox_id(TextureView)), PanDraggerLink))) {
                return 0;
            }
            zox_tst_ui_pointer_position(world, canvas, t->picture, &t->from);
            zox_tst_mouse_right(int2_add(t->at, (int2) { 32, 12 }), 1);
            break;
        default: {
            zox_tst_waiting = "it dragged with the mouse";
            int2 now;
            if (!zox_tst_ui_pointer_position(world, canvas, t->picture, &now) || !int2_equals(int2_sub(now, t->from), (int2) { 30, 10 })) {
                return 0;
            }
            zox_tst_mouse_right(int2_add(t->at, (int2) { 32, 12 }), 0);
            const char* names[1] = { "texture_view" };
            zox_tst_viewer_release(names, 1);
            return 1;
        }
    }
    t->step++;
    return 0;
}
