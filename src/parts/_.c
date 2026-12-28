/*
 * +------------------------------------------------------+
 * | Zox Module: Parts                                    |
 * |                                                      |
 * |  Combine Items - Body - Gear - UI                    |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *  Used By
 *
 *      - Characters
 *
 *  TODO
 *
 *      - Support for multi chunk voxes
 *      - make use TargetChunkLod
 *          - and load/unload depth based on that
 *
*/
#define body_anchor_core 0
#define body_anchor_top 1
#define body_anchor_bottom 2
#define body_anchor_right 3
#define body_anchor_left 4
#define body_anchor_back 5
#define body_anchor_forward 6
#define body_anchor_over 7      // covers its parent (clothes): centred on x and z, bottoms aligned, can be bigger

#include "com/_.c"
#include "sta/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "dbg/_.c"
#include "eve/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_parts(ecs* world) {
    zox_module(parts);
    zox_components_parts(world);
    zox_events_parts(world);
    zox_systems_parts(world);
#ifdef zox_tests
    zox_tsts_parts(world);
#endif
    spawn_prefabs_parts(world);
    add_taskbar_button(world, (TaskbarData) {
        .index = 6,
        .spawn = &spawn_player_menu_body,
        .component_id = zox_id(MenuBody),
        .texture_name = "taskbar_body",
        .tooltip_text = "Parts"
    });
}
