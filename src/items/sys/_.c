#include "activate.c"
#include "swing.c"
#include "death.c"
#include "state.c"
#include "../eve/quantity_zero.c"

void zox_systems_items(ecs* world) {
    // NOTE: Timing issues due to Queue Clearing
    // main thread: it starts a swing with skeleton_swing_begin, which writes where swing_mark_system reads (the skeleton should answer an ask)
    zox_system_1(
        item_activate_system,
        zoxp_spawn,
        [in] timers.Activate,
        [in] items.Quantity,
        [none] ItemBlock
    );
    // main thread: the same swing write as item_activate_system
    zox_system_1(
        item_swing_system,
        zoxp_spawn,
        [in] timers.Activate,
        [none] items.Sword
    );
    zox_system(
        quantity_zero_system,
        zoxp_update,
        [in] items.Quantity,
        [none] items.Item
    );
    // States
    zox_system(
        quantity_dirty_system,
        zoxp_remove,
        [none] items.QuantityDirty
    );
}
