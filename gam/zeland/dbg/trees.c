// --zeland-trees <folder>: pictures of its trees (models/poly/fun/tree.c), then quits (bsh/tools/view_trees.sh, with --autostart)
//  - each kind, then all, small to tall and a seed each, over the sea in the sun; then the forest as it's played and from above
#define zeland_trees_wait 120.0     // seconds, then it gives up
#define zeland_trees_shots 6
#define zeland_trees_row 6

typedef struct {
    char out[200];
    int shot, frames;
    double begun;
} ZelandTrees;
zoxc_custom(ZelandTrees);
zox_tag(ZelandTreeShown);

static void zeland_trees_show(ecs* world, int shot, float3 at) {
    for (int row = 0; row < tree_kinds; row++) {
        for (int i = 0; i < zeland_trees_row && (shot == tree_kinds || shot == row); i++) {
            const float3 off = { (i - (zeland_trees_row - 1) * 0.5f) * 3, 0, shot == tree_kinds ? (1 - row) * 4 : 0 };
            const entity e = spawn_tree_mesh(world, 0, float3_add(at, off), row * 100 + i + 1, tree_form_new(row, 1.5f + i * 0.7f));
            zox_add(e, ZelandTreeShown);
        }
    }
}

void zeland_trees_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ZelandTrees);
    static const char* names[zeland_trees_shots] = { "1_fir", "2_broad", "3_tall", "4_all", "5_forest", "6_island" };
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(ZelandTrees, trees);
        const double now = zox_current_time;
        trees->begun = trees->begun ? trees->begun : now;
        if (zox_screenshot_request[0]) {
            continue;
        }
        if (trees->shot == zeland_trees_shots || now - trees->begun > zeland_trees_wait) {
            if (trees->shot < zeland_trees_shots) {
                zox_loge("[trees] gave up at picture [%i]", trees->shot);
            }
            engine_end();
            continue;
        }
        const entity player = zox_players[0];
        const entity character = zox_valid(player) ? zox_get_link(world, player, CharacterLink) : 0;
        const entity camera = zox_valid(player) ? zox_get_link(world, player, CameraLink) : 0;
        if (!zox_valid(character) || !zox_valid(camera) || zox_getv(player, PlayerState) != zox_player_state_playing ||
            zox_getv(camera, CameraState) != zox_camera_state_third_person || zox_getv(camera, CameraLids) > 0) {
            continue;
        }
        const float3 high = { 0, 200, 0 };
        if (!trees->frames++) {
            zox_each_begin(ZelandTreeShown);
                zox_delete(e);
            zox_each_end();
            if (trees->shot <= tree_kinds) {
                zeland_trees_show(world, trees->shot, high);
            }
        }
        // the camera let go of its character, where each picture's taken from
        if (zox_get_link(world, camera, CameraTarget)) {
            zox_unlink(world, camera, CameraTarget, character);
        }
        const float3 stands = zox_getv(character, Position3D);
        float3 eye = float3_add(high, (float3) { 0, 3.2f, 13 }), to = float3_add(high, (float3) { 0, 1.9f, 0 });
        if (trees->shot == tree_kinds) {
            eye = float3_add(high, (float3) { 0, 9, 17 });
        } else if (trees->shot == 4) {
            eye = float3_add(stands, (float3) { 2, 2.5f, 8 });
            to = float3_add(stands, (float3) { 0, 1.5f, -4 });
        } else if (trees->shot == 5) {
            eye = float3_add(stands, (float3) { 20, 45, 60 });
            to = float3_add(stands, (float3) { 0, 5, -20 });
        }
        zox_setv(camera, Position3D, eye);
        zox_setv(camera, Rotation3D, camera_look_at(eye, to));
        if (trees->frames == 20) {
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s/%s.bmp", trees->out, names[trees->shot]);
            trees->shot++;
            trees->frames = 0;
        }
    }
    zox_sys_on_end();
} zoxd_system(zeland_trees_system);
