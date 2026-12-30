#include "map_pixel.c"
#include "marker_edge.c"
#include "markers.c"
#include "look.c"
#include "npc_markers.c"
#include "menu_map.c"
#include "compass.c"
#include "position.c"
#include "map2.c"

void zox_tsts_maps(ecs* world) {
    zox_tst_add("map_position", zox_tst_map_position_ready, zox_tst_map_position_check, 10);
    zox_tst_set_setup("map_position", NULL, 1);
    zox_tst_set_manual("map_position");
    zox_tst_add("map2", zox_tst_map_position_ready, zox_tst_map2_check, 10);
    zox_tst_set_setup("map2", NULL, 1);
    zox_tsts_map_pixel(world);
    zox_tsts_map_markers(world);
    zox_tst_add("map_marker_edge", zox_tst_map_marker_edge_ready, zox_tst_map_marker_edge_check, 10);
    zox_tst_set_setup("map_marker_edge", NULL, 1);
    zox_tst_add("map_look", zox_tst_map_look_ready, zox_tst_map_look_check, 10);
    zox_tst_set_setup("map_look", NULL, 1);
    zox_tst_add("map_pan", zox_tst_map_pan_ready, zox_tst_map_pan_check, 20);
    zox_tst_set_setup("map_pan", NULL, 1);
    zox_tsts_map_npc_markers(world);
    zox_tsts_map_compass(world);
    zox_tst_add("menu_map", zox_tst_menu_map_ready, zox_tst_menu_map_check, 30);
    zox_tst_set_setup("menu_map", NULL, 1);
    zox_tst_ui_set_app("menu_map");
}
