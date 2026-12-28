// tst: model_view, a mesh opened in its viewer from the inspector (no realm, the ui fixture)
//  - a red square 2 metres a side, 10 along and 5 up in its own space: in the middle of the picture, all of it in view, by an
//    instance of it (no copy); the mesh itself isn't moved, and the game's camera doesn't draw the one in the viewer
//  - the right button held, a move of the mouse turns the camera round it, as far from it as it was; the wheel brings it nearer
//  - run: bash bsh/tst.sh model_view
typedef struct {
    int step;
    entity source, window, picture, camera;
    int2 at;
    int4 bounds;
    float3 position;
    float distance;
} model_test;
static model_test model_t;
static const float3 model_test_place = { 0, 0, -30 };
static const color model_test_color = { 200, 40, 40, 255 };

static entity model_test_spawn(ecs* world) {
    MeshVertices vertices = { 0 };
    MeshIndicies indices = { 0 };
    MeshColors colors = { 0 };
    initialize_MeshVertices(&vertices, 6);
    initialize_MeshIndicies(&indices, 6);
    initialize_MeshColors(&colors, 6);
    zox_tst_lit_quad(&vertices, &indices, &colors, 0, (float3) { 9, 4, 0 }, (float3) { 11, 4, 0 }, (float3) { 11, 6, 0 }, (float3) { 9, 6, 0 });
    for (int i = 0; i < 6; i++) {
        colors.value[i] = (color) { model_test_color.r, model_test_color.g, model_test_color.b, 0 };
    }
    return spawn_lit_mesh(world, 0, model_test_place, vertices, indices, colors);
}

static float model_test_distance(ecs* world) {
    return float3_distance(zox_getv(model_t.camera, Position3D), zox_getv(model_t.camera, ViewOrbit).centre);
}

// its pixels in a picture, those at the edge of the viewer's too
static int model_test_lit(int slot, int* edge) {
    const int2 size = zox_tst_viewer_size;
    const byte* pixels = zox_tst_viewer_shots[slot];
    zox_tst_check(pixels != NULL, "no screen read in slot [%i]", slot);
    const int4 b = model_t.bounds;
    int lit = 0;
    *edge = 0;
    for (int y = int_max(0, b.z); pixels && y < int_min(size.y, b.w); y++) {
        for (int x = int_max(0, b.x); x < int_min(size.x, b.y); x++) {
            const byte* c = zox_tst_pixel(pixels, size, x, size.y - 1 - y);
            const byte is_lit = c[0] > 120 && c[0] > 4 * c[1];     // redder than the grid's axis; the mesh itself is dim, far off
            lit += is_lit;
            *edge += is_lit && (x < b.x + 4 || x >= b.y - 4 || y < b.z + 4 || y >= b.w - 4);
        }
    }
    return lit;
}

static byte zox_tst_model_view_ready(ecs* world) {
    model_test* t = &model_t;
    zox_tst_progress(t->step);
    const entity canvas = t->source ? get_editor_canvas(world) : zox_tst_ui_fixture_canvas(world);
    if (!canvas) {
        return 0;
    }
    switch (t->step) {
        case 0:
            zox_tst_waiting = "the screen fader to fade out";
            if (zox_tst_screen_fading(world)) {
                return 0;
            }
            if (!zox_get_child_by_id(world, dbg_player, zox_id(InputActions))) {
                spawn_input_actions(world, dbg_player);
            }
            zox_tst_viewer_game(world, (float3) { 0, 1, 5 });
            t->source = model_test_spawn(world);
            zox_defer_begin();
            spawn_inspector(world, canvas, dbg_player, t->source);
            zox_defer_end();
            break;
        case 1:
            zox_tst_waiting = "the mesh uploaded, and the inspector's row to open it";
            if (!zox_getv(t->source, MeshRenderCount) || !zox_tst_viewer_row(world, canvas, zox_id(MeshVertices), 0) ||
                zox_getv(get_canvas_inspector(world, canvas), LocalScale1) != 1) {
                return 0;
            }
            zox_tst_click(world, dbg_player, zox_tst_viewer_row(world, canvas, zox_id(MeshVertices), 0));
            break;
        case 2: {
            zox_tst_waiting = "it fitted in its picture";
            t->window = zox_get_child_by_id(world, canvas, zox_id(ModelUI));
            t->picture = t->window ? zox_get_child_by_id_recursive(world, t->window, zox_id(ViewerPicture)) : 0;
            t->camera = t->picture ? zox_get_link(world, t->picture, CameraLink) : 0;
            const entity shown = t->camera ? zox_get_child_by_id(world, t->camera, zox_id(RendererInstance)) : 0;
            if (!shown || !zox_tst_viewer_open(world, t->window) || zox_has(shown, ModelView) || zox_has(t->camera, CameraIdle) ||
                !zox_getv(t->camera, FrameBufferLink) || !zox_tst_ui_pointer_position(world, canvas, t->picture, &t->at) ||
                fabsf(model_test_distance(world) - zox_getv(t->camera, ViewOrbit).distance) > 0.01f) {
                return 0;
            }
            zox_tst_check(zox_get_link(world, shown, InstanceLink) == t->source, "it's a copy, not the mesh itself");
            t->bounds = zox_tst_viewer_bounds(world, canvas, t->picture);
            zox_tst_mouse_right(t->at, 0);
            break;
        }
        case 3:
            if (!zox_tst_viewer_shot(0)) {
                return 0;
            }
            break;
        case 4: {
            zox_tst_waiting = "the mouse on the picture";
            if (zox_get_link(world, dbg_player, ViewerLink) != t->picture || !viewer_map_on(world, dbg_player, zox_id(MapViewer))) {
                return 0;
            }
            int edge;
            const int4 b = t->bounds;
            const int lit = model_test_lit(0, &edge);
            zox_tst_check(lit > (b.y - b.x) * (b.w - b.z) / 12 && !edge, "it's [%i] pixels of the picture, [%i] at its edge", lit, edge);
            t->position = zox_getv(t->camera, Position3D);
            t->distance = model_test_distance(world);
            zox_tst_mouse_right(t->at, 1);
            break;
        }
        case 5:
            zox_tst_waiting = "the right button to hold it";
            if (!viewer_map_on(world, dbg_player, zox_id(MapViewerHeld))) {
                return 0;
            }
            zox_tst_mouse_right(int2_add(t->at, (int2) { 60, 0 }), 1);
            break;
        case 6:
            zox_tst_waiting = "the camera turned round it";
            if (float3_distance(zox_getv(t->camera, Position3D), t->position) < 0.1f) {
                return 0;
            }
            zox_tst_check(fabsf(model_test_distance(world) - t->distance) < 0.01f, "turned, it's [%.2f] away, not [%.2f]", model_test_distance(world), t->distance);
            zox_mouse_fake_wheel = (int2) { 0, 1 };
            break;
        case 7:
            zox_tst_waiting = "the wheel to bring it nearer";
            zox_mouse_fake_wheel = int2_zero;
            if (model_test_distance(world) > t->distance - 0.1f) {
                return 0;
            }
            zox_tst_mouse_right(t->at, 0);
            zox_tst_click(world, dbg_player, dock_tab_button(world, canvas, 0));
            break;
        case 8:
            zox_tst_waiting = "the game's tab, the viewer's camera idle";
            if (!zox_has(t->camera, CameraIdle)) {
                return 0;
            }
            if (!zox_tst_viewer_shot(1)) {
                return 0;
            }
            break;
        default: {
            int edge;
            const int game = model_test_lit(1, &edge);
            zox_tst_check(!game, "[%i] pixels of it in the game's picture", game);
            zox_tst_check(float3_equals(zox_getv(t->source, Position3D), model_test_place), "the mesh was moved");
            const char* names[2] = { "model_view", "model_game" };
            zox_tst_viewer_release(names, 2);
            return 1;
        }
    }
    t->step++;
    return 0;
}
