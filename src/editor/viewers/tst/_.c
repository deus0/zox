// a viewer's window in its tab, done popping in
static byte zox_tst_viewer_open(ecs* world, entity window) {
    return zox_valid(window) && zox_has(window, DockTab) && zox_getv(window, LocalScale1) == 1;
}

static void zox_tst_viewer_photo(const char* name) {
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(name));
}

static byte* zox_tst_viewer_shots[4];    // the screen read at a step, as many as a test keeps
static int2 zox_tst_viewer_size;

// the screen read into a slot: 1 once it is (the first call asks for it, a frame later it is there)
static byte zox_tst_viewer_shot(int slot) {
    zox_tst_viewer_shots[slot] = zox_tst_screen(&zox_tst_viewer_size);
    return zox_tst_viewer_shots[slot] != NULL;
}

// the shots kept as pngs if the test failed, then freed: last in its check
static void zox_tst_viewer_release(const char** names, int count) {
    for (int i = 0; i < count; i++) {
        zox_tst_look(names[i], zox_tst_viewer_shots[i], zox_tst_viewer_size);
        free(zox_tst_viewer_shots[i]);
        zox_tst_viewer_shots[i] = NULL;
    }
}

// where an element is on the screen, y from the bottom
static int4 zox_tst_viewer_bounds(ecs* world, entity canvas, entity e) {
    CanvasViewport viewport;
    get_canvas_viewport(world, canvas, &viewport);
    return get_element_pointer_bounds(world, &viewport, e, zox_getv(e, Position2), zox_getv(e, LayoutSize));
}

// how much of that part of the screen two shots differ in, 0 to 1 (1 without them)
static float zox_tst_viewer_photos_differ(int slot_a, int slot_b, int4 bounds) {
    const int2 size = zox_tst_viewer_size;
    const byte* a = zox_tst_viewer_shots[slot_a];
    const byte* b = zox_tst_viewer_shots[slot_b];
    int count = 0, differs = 0;
    if (a && b) {
        for (int y = int_max(0, bounds.z); y < int_min(size.y, bounds.w); y++) {
            for (int x = int_max(0, bounds.x); x < int_min(size.x, bounds.y); x++, count++) {
                differs += zox_tst_pixel_difference(zox_tst_pixel(a, size, x, size.y - 1 - y), zox_tst_pixel(b, size, x, size.y - 1 - y)) > 12;
            }
        }
    }
    return count ? differs / (float) count : 1;
}

// the game's camera in a plain void, still
static void zox_tst_viewer_game(ecs* world, float3 position) {
    zox_tst_lids_make_void(world, main_cameras[0]);
    zox_setv(main_cameras[0], CameraNoise, 0);
    zox_setv(main_cameras[0], Position3D, position);
    zox_setv(main_cameras[0], Rotation3D, quaternion_identity);
}

// the inspector's row that opens a viewer of a component, or the component's own, 0 till it's there
static entity zox_tst_viewer_row(ecs* world, entity canvas, entity component, byte own) {
    const entity list = get_editor_window_list(world, get_canvas_inspector(world, canvas));
    entity_array_d* rows = list ? zox_children_collect(world, list, zox_id(ComponentTarget)) : NULL;
    entity found = 0;
    for (size_t i = 0; rows && i < rows->size && !found; i++) {
        const entity row = rows->data[i];
        found = zox_getv(row, ComponentTarget) == component && zox_has(row, ComponentType) == own ? row : 0;
    }
    if (rows) {
        dispose_entity_array_d(rows);
    }
    return found;
}

#include "scene.c"
#include "texture.c"
#include "model.c"
#include "sound.c"
#include "open.c"

static void zox_tst_add_viewer(const char* name, byte (*ready)(ecs* world)) {
    zox_tst_add(name, ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_args(name, "--window 640x360");
    zox_tst_set_setup(name, zox_tst_ui_screen_setup_or(NULL), 1);
    zox_tst_ui_set_app(name);
    zox_tst_set_manual(name);
}

static void zox_tsts_viewers(void) {
    zox_tst_add_viewer("scene_view", zox_tst_scene_view_ready);
    zox_tst_add_viewer("texture_view", zox_tst_texture_view_ready);
    zox_tst_add_viewer("model_view", zox_tst_model_view_ready);
    zox_tst_add_viewer("sound_view", zox_tst_sound_view_ready);
    zox_tst_add_viewer("viewer_open", zox_tst_viewer_open_ready);
}
