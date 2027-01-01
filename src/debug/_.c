
// TODO: Remove this module, just use module dbg folders
#include "com/_.c"
#include "fun/_.c"
#include "dbg/_.c"
#include "ins/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "ins/visual_tests_tst.c"
#include "ins/gizmos_tst.c"
#include "ins/split_huds_tst.c"
#include "ins/map_markers_tst.c"
#include "ins/control_tst.c"
#include "ins/name_labels_tst.c"
#include "dbg/export_tst.c"
#include "dbg/block_views.c"    // captures to look at, not checks (bsh/tools): run by name (zox_tst_set_tool)
#endif

void dispose_debug(ecs* world, void* ctx) {
    dispose_amd();
}

static void process_launch_debug(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (!launch_argument(world, it->entities[i], zox_lookup(world, "debug"), argv)) {
            continue;
        }
        if (!strcmp(argv[1], "--camera-gizmos")) {
            zox_camera_gizmos = 1;
        } else if (!strcmp(argv[1], "--grid")) {
            zox_add(zox_lookup(world, "debug"), ViewGrid);
        } else if (!strcmp(argv[1], "--control") && argv[2][0]) {
            control_pipe_open(world, argv[2]);
        } else if (!strcmp(argv[1], "--export") && argv[2][0]) {
            entity_export_launch(world, argv[2]);
        }
        realm_blocks_view_argument(world, argv[1], argv[2]);
        model_sheet_argument(world, argv[1], argv[2]);
    }
}

void import_debug(ecs* world) {
    zox_module(debug);
    zox_components_debug(world);
    spawn_launch_arg(world, zox_lookup(world, "debug"), "--camera-gizmos");
    spawn_launch_arg(world, zox_lookup(world, "debug"), "--control");
    spawn_launch_arg(world, zox_lookup(world, "debug"), "--grid");
    zox_on_add(process_launch_debug, [none] args.ArgInvoke);
#ifdef zox_debug
    zox_on_add(sound_debug_event, [in] sounds.SoundData, [none] sounds.Sound, [none] core.Dirty);
#endif
    zox_system_1(
        ray_debug_system,
        zoxp_spawn,
        [in] raycasts.RaycastOrigin,
        [in] raycasts.RaycastNormal
    );
    spawn_realm_blocks_view(world);
    spawn_model_sheets(world);
    register_entity_export(world);
    zoxd_systems_light3_debug(world);
    zox_systems_tunks_debug(world);
    initialize_amd();
    zox_module_dispose(dispose_debug);
    register_visual_tests(world);
    register_gizmos_settings(world);
    register_debug_commands(world);
    register_control_pipe(world);
#ifdef zox_tests
    zox_tst_add("entity_export", zox_tst_maths_ready, zox_tst_export_check, 10);
    zox_tst_set_setup("entity_export", NULL, 1);
    zox_tols_debug(world);
#ifndef zox_module_universe
    zox_tst_add("visual_tests", zox_tst_visual_tests_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_setup("visual_tests", NULL, 1);
    zox_tst_add("gizmo_settings", zox_tst_gizmo_settings_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_setup("gizmo_settings", NULL, 1);
    zox_tst_add("coop_map_markers", zox_tst_coop_map_markers_ready, zox_tst_coop_map_markers_check, 120);
    zox_tst_set_manual("coop_map_markers");
    zox_tst_set_setup("coop_map_markers", zox_tst_split_screen_huds_setup, 0);
    zox_tst_add("coop_map_markers_flight", zox_tst_coop_map_markers_ready, zox_tst_coop_map_markers_flight_check, 120);
    zox_tst_set_setup("coop_map_markers_flight", zox_tst_coop_map_markers_flight_setup, 0);
    zox_tst_set_game("coop_map_markers_flight");
    zox_tst_add("split_screen_huds", zox_tst_split_screen_huds_ready, zox_tst_split_screen_huds_check, 120);
    zox_tst_set_setup("split_screen_huds", zox_tst_split_screen_huds_setup, 0);
    zox_tst_set_game("split_screen_huds");
    zox_tst_set_app("visual_tests");
    zox_tst_set_app("gizmo_settings");
    zox_tst_add("control_set", zox_tst_control_set_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_setup("control_set", NULL, 1);
    zox_tst_set_app("control_set");
    zox_tst_add("control_near", zox_tst_control_near_ready, zox_tst_control_near_check, 240);
    zox_tst_set_setup("control_near", zox_tst_xr_door_setup, 1);
    zox_tst_add("control_goto_door", zox_tst_control_goto_door_ready, zox_tst_control_goto_check, 240);
    zox_tst_set_setup("control_goto_door", zox_tst_xr_door_setup, 1);
    zox_tst_add("control_goto_npc", zox_tst_control_goto_npc_ready, zox_tst_control_goto_check, 240);
    zox_tst_set_setup("control_goto_npc", zox_tst_level_setup, 0);
    zox_tst_add("name_labels", zox_tst_name_labels_ready, zox_tst_name_labels_check, 240);
    zox_tst_set_game("name_labels");
    zox_tst_add("xr_name_labels", zox_tst_xr_name_labels_ready, zox_tst_name_labels_check, 240);
    zox_tst_set_setup("xr_name_labels", zox_tst_xr_door_setup, 1);
    zox_tst_set_app("coop_map_markers");
#endif
#endif
}
