// tst: scene_view, the scene window by the mouse and keys, through the player's actions (no realm, the ui fixture)
//  - opened it's a tab over the view, picked, seen by a camera of its own; the game's camera stays where it is
//  - the wheel moves its camera ahead; the right button held, a move of the mouse turns it, W flies it a frame's way at its
//    speed (a fixed clock) and the wheel changes that speed, not its place; let go, W does nothing
//  - it's clicked as a button is (who's there gets inspected)
//  - the game's tab picked, its camera draws no more, till it's picked again
//  - the grid by pictures, both cameras over plain ground: the scene's differs with its button off, the game's is as it was
//    before there was a grid
//  - run: bash bsh/tst.sh scene_view
#define scene_frame (1.0 / 60)
static const float3 scene_game_position = { 0, 2, 0 };

typedef struct {
    int step, wheel;
    entity window, picture, camera;
    int2 at;
    int4 bounds;        // the picture's on the screen
    float3 position, euler;
    float speed;
} scene_test;
static scene_test scene_t;

static void scene_mouse(byte held) {
    zox_tst_mouse_right(scene_t.at, held);
    zox_mouse_fake_wheel = (int2) { 0, scene_t.wheel };
    scene_t.wheel = 0;
}

static void scene_key(ecs* world, byte key, byte down) {
    keyboard_set_key(world, keyboard_get_key(world, zox_get_child_by_id(world, dbg_player, zox_id(Keyboard)), key), down);
}

static float scene_moved(ecs* world) {
    return float3_length(float3_sub(zox_getv(scene_t.camera, Position3D), scene_t.position));
}

static byte zox_tst_scene_view_ready(ecs* world) {
    scene_test* t = &scene_t;
    zox_tst_step(scene_frame);
    zox_tst_progress(t->step);
    const entity canvas = t->window ? get_editor_canvas(world) : zox_tst_ui_fixture_canvas(world);
    if (!canvas) {
        return 0;
    }
    switch (t->step) {
        case 0:
            zox_tst_waiting = "the screen fader to fade out";
            if (zox_tst_screen_fading(world)) {
                return 0;
            }
            zox_tst_viewer_game(world, scene_game_position);
            break;
        case 1:
            if (!zox_tst_viewer_shot(0)) {
                return 0;
            }
            break;
        case 2:
            if (!zox_get_child_by_id(world, dbg_player, zox_id(InputActions))) {
                spawn_input_actions(world, dbg_player);
            }
            zox_defer_begin();
            toggle_scene(world);
            zox_defer_end();
            break;
        case 3:
            zox_tst_waiting = "the scene over the view, drawing";
            t->window = zox_get_child_by_id(world, canvas, zox_id(SceneUI));
            t->picture = t->window ? zox_get_child_by_id_recursive(world, t->window, zox_id(ViewerPicture)) : 0;
            t->camera = t->picture ? zox_get_link(world, t->picture, CameraLink) : 0;
            if (!t->camera || !zox_has(t->window, DockTab) || zox_has(t->camera, CameraIdle) || !zox_getv(t->camera, FrameBufferLink) ||
                zox_get_link(world, dock_tabs_strip(world, canvas), ActiveLink) != dock_tab_button(world, canvas, t->window) ||
                !zox_tst_ui_pointer_position(world, canvas, t->picture, &t->at)) {
                return 0;
            }
            t->position = zox_getv(t->camera, Position3D);
            scene_mouse(0);
            break;
        case 4:
            zox_tst_waiting = "the mouse on the picture";
            if (zox_get_link(world, dbg_player, ViewerLink) != t->picture || !viewer_map_on(world, dbg_player, zox_id(MapViewer))) {
                return 0;
            }
            t->wheel = 2;
            scene_mouse(0);
            break;
        case 5: {
            zox_tst_waiting = "the wheel to move it";
            scene_mouse(0);
            if (!scene_moved(world)) {
                return 0;
            }
            const float3 ahead = float4_rotate_float3(zox_getv(t->camera, Rotation3D), (float3) { 0, 0, -1 });
            const float3 way = float3_sub(zox_getv(t->camera, Position3D), t->position);
            zox_tst_check(float3_dot(ahead, way) > 0.99f * scene_moved(world), "the wheel didn't move it ahead");
            t->euler = zox_getv(t->camera, Euler);
            scene_mouse(1);
            break;
        }
        case 6:
            zox_tst_waiting = "the right button to hold it";
            if (!viewer_map_on(world, dbg_player, zox_id(MapViewerHeld))) {
                return 0;
            }
            t->at = int2_add(t->at, (int2) { 20, 10 });
            scene_mouse(1);
            break;
        case 7: {
            zox_tst_waiting = "the mouse to turn it";
            const float3 euler = zox_getv(t->camera, Euler);
            if (euler.x == t->euler.x) {
                return 0;
            }
            zox_tst_check(euler.x > t->euler.x && euler.y < t->euler.y, "right and up turned it [%.3f %.3f] from [%.3f %.3f]", euler.x, euler.y, t->euler.x, t->euler.y);
            t->speed = zox_getv(t->camera, FlySpeed);
            t->position = zox_getv(t->camera, Position3D);
            t->wheel = 1;
            scene_mouse(1);
            break;
        }
        case 8:
            zox_tst_waiting = "the wheel to speed it up";
            scene_mouse(1);
            if (zox_getv(t->camera, FlySpeed) == t->speed) {
                return 0;
            }
            zox_tst_check(!scene_moved(world), "held, the wheel moved it");
            t->speed = zox_getv(t->camera, FlySpeed);
            scene_key(world, zox_key_w, 1);
            break;
        case 9:
            zox_tst_waiting = "W to fly it";
            if (!scene_moved(world)) {
                return 0;
            }
            zox_tst_check(fabsf(scene_moved(world) - t->speed * scene_frame) < 0.001f, "it flew [%.4f] in a frame, not [%.4f]",
                scene_moved(world), t->speed * scene_frame);
            scene_mouse(0);
            break;
        case 10:
            zox_tst_waiting = "the button let go";
            if (viewer_map_on(world, dbg_player, zox_id(MapViewerHeld))) {
                return 0;
            }
            t->position = zox_getv(t->camera, Position3D);
            break;
        case 11:
            zox_tst_check(!scene_moved(world), "let go, W still flies it");
            zox_tst_check(!zox_getv(zox_get_child_by_id(world, dbg_player, zox_id(Mouse)), MouseLock), "let go, the mouse is still locked");
            scene_key(world, zox_key_w, 0);
            zox_setv(t->camera, Position3D, scene_game_position);
            zox_setv(t->camera, Euler, float3_zero);
            break;
        case 12:
            zox_tst_mouse(t->at, 1);
            break;
        case 13:
            zox_tst_waiting = "the left button's click on it";
            zox_tst_mouse(t->at, 0);
            if (zox_getv(t->picture, Clicker) != dbg_player) {
                return 0;
            }
            break;
        case 14:
            t->bounds = zox_tst_viewer_bounds(world, canvas, t->picture);
            if (!zox_tst_viewer_shot(1)) {
                return 0;
            }
            break;
        case 15:
            zox_tst_click(world, dbg_player, dock_tab_button(world, canvas, 0));
            break;
        case 16:
            zox_tst_waiting = "the scene behind the game's tab, its camera idle";
            if (!zox_has(t->window, DockBehind) || !zox_has(t->camera, CameraIdle)) {
                return 0;
            }
            if (!zox_tst_viewer_shot(2)) {
                return 0;
            }
            break;
        case 17:
            zox_tst_click(world, dbg_player, dock_tab_button(world, canvas, t->window));
            break;
        case 18:
            zox_tst_waiting = "the scene again, its camera drawing";
            if (zox_has(t->window, DockBehind) || zox_has(t->camera, CameraIdle)) {
                return 0;
            }
            zox_tst_click(world, dbg_player, zox_get_child_by_id_recursive(world, t->window, zox_id(SceneGridButton)));
            break;
        case 19:
            zox_tst_waiting = "the grid off";
            if (zox_getv(zox_get_child_by_id_recursive(world, t->window, zox_id(SceneGridButton)), ActiveState)) {
                return 0;
            }
            if (!zox_tst_viewer_shot(3)) {
                return 0;
            }
            break;
        default: {
            const float scene = zox_tst_viewer_photos_differ(1, 3, t->bounds), game = zox_tst_viewer_photos_differ(0, 2, t->bounds);
            zox_log("[tst] scene_view: the grid is [%.3f] of the scene's picture, [%.3f] of the game's changed", scene, game);
            zox_tst_check(scene > 0.02f && scene < 0.9f, "the grid's button changed [%.3f] of the scene's picture", scene);
            zox_tst_check(game < 0.001f, "the grid changed [%.3f] of the game's picture", game);
            zox_tst_check(float3_equals(zox_getv(main_cameras[0], Position3D), scene_game_position), "the game's camera moved");
            const char* names[4] = { "game_before", "scene_grid", "game_after", "scene_bare" };
            zox_tst_viewer_release(names, 4);
            return 1;
        }
    }
    t->step++;
    return 0;
}
