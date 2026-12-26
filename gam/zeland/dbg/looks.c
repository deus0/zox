// --zeland-looks <folder>: pictures of zeland from the same places, with neither, one and both of Colour Grading and
//  Pixelation, then quits (bsh/tools/view_zeland.sh, with --autostart)
//  - its orbit camera on its character: as it's played, far off over the island, by a rock, and down at the ground; at each,
//    once the camera's still, the four looks: <view>_<look>.bmp, and each one's frame time
#define zeland_looks_wait 240.0     // seconds, then it gives up
#define zeland_looks_settle 5       // frames for a setting to show
#define zeland_looks_timed 40       // frames timed

typedef struct {
    char out[200];
    int view, look, frames;     // look -1: its camera's on its way
    double begun, from;
    float3 last;                // where the camera was
} ZelandLooks;
zoxc_custom(ZelandLooks);

typedef struct {
    const char* name;
    float distance, pitch, yaw;
    byte by_rock;
} zeland_view;
static const zeland_view zeland_views[] = {
    { "1_player", 6, 0.35f, 0, 0 },
    { "2_overview", 48, 0.42f, 0.5f, 0 },
    { "3_rock", 2.6f, 0.3f, 1.1f, 1 },
    { "4_ground", 4, 0.9f, 2.4f, 1 },
};
#define zeland_views_count (int) (sizeof(zeland_views) / sizeof(*zeland_views))
static const char* zeland_look_names[4] = { "1_neither", "2_grading", "3_pixelation", "4_both" };   // bit 0 grading, 1 pixelation

// the character stood by the nearest of the biggest rocks, on the ground there
static void zeland_looks_by_rock(ecs* world, entity character) {
    const float3 from = zox_getv(character, Position3D);
    float nearest = 1000;
    float3 at = from;
    zox_each_begin(Loose3D);
        const float3 half = zox_getv(e, Bounds3D), place = zox_getv(e, Position3D);
        const float away = float3_distance(place, from);
        if (half.x >= zeland_rock_size[zeland_rock_sizes - 1].x && away < nearest) {
            nearest = away;
            at = (float3) { place.x, 0, place.z + half.x + half.z + 0.3f };
        }
    zox_each_end();
    const entity terrain = zox_get_link(world, character, TerrainLink);
    collider_heights3 ground;
    if (nearest == 1000 || !zox_valid(terrain) || !poly_ground(world, terrain, &ground)) {
        return;
    }
    const float3 origin = zox_getv(terrain, Position3D);
    at.y = origin.y + collider_height_at(ground.heights, ground.cells, ground.size, at.x - origin.x, at.z - origin.z) + 0.52f;
    zox_setv(character, Position3D, at);
    zox_setv(character, Velocity3D, float3_zero);
}

void zeland_looks_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ZelandLooks);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(ZelandLooks, looks);
        const double now = get_time_ms();
        looks->begun = looks->begun ? looks->begun : now;
        if (looks->view == zeland_views_count || now - looks->begun > zeland_looks_wait * 1000) {
            if (looks->view < zeland_views_count) {
                zox_loge("[looks] gave up at view [%i]", looks->view);
            }
            if (!zox_screenshot_request[0]) {
                engine_end();
            }
            continue;
        }
        const entity player = zox_players[0];
        const entity character = zox_valid(player) ? zox_get_link(world, player, CharacterLink) : 0;
        const entity camera = zox_valid(player) ? zox_get_link(world, player, CameraLink) : 0;
        if (!zox_valid(character) || !zox_valid(camera) || zox_getv(player, PlayerState) != zox_player_state_playing ||
            zox_getv(camera, CameraState) != zox_camera_state_third_person || zox_screenshot_request[0] ||
            zox_getv(camera, CameraLids) > 0) {      // its eyes open first
            continue;
        }
        const zeland_view* view = &zeland_views[looks->view];
        looks->frames++;
        if (looks->look < 0) {
            const float3 position = zox_getv(camera, Position3D);
            if (zox_getv(camera, OrbitDistance) != view->distance) {
                orbit_distance_max = fmaxf(orbit_distance_max, view->distance);
                zox_setv(camera, OrbitDistance, view->distance);
                zox_setv(camera, Euler, ((float3) { view->pitch, view->yaw, 0 }));
                if (view->by_rock) {
                    zeland_looks_by_rock(world, character);
                }
                looks->frames = 0;
            } else if (float3_distance(position, looks->last) >= 0.005f) {
                looks->frames = 0;
            }
            looks->last = position;
            if (looks->frames < 10) {
                continue;
            }
            looks->look = 0;
            looks->frames = 0;
        }
        if (!looks->frames) {
            set_app_setting_byte(world, main_app, "Colour Grading", looks->look & 1);
            set_app_setting_byte(world, main_app, "Pixelation", looks->look >> 1);
        } else if (looks->frames == zeland_looks_settle) {
            looks->from = now;
        } else if (looks->frames == zeland_looks_settle + zeland_looks_timed) {
            zox_log("[looks] %s %s [%.2f] ms a frame", view->name, zeland_look_names[looks->look], (now - looks->from) / zeland_looks_timed);
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s/%s_%s.bmp", looks->out, view->name, zeland_look_names[looks->look]);
            looks->frames = -1;     // the next look's first is 0
            if (++looks->look == 4) {
                looks->look = -1;
                looks->view++;
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(zeland_looks_system);
