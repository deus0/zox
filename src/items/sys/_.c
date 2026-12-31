#include "activate.c"
#include "swing.c"
#include "death.c"
#include "state.c"
#include "../eve/quantity_zero.c"

void zox_systems_items(ecs* world) {
    // NOTE: Timing issues due to Queue Clearing; main thread on purpose: item_activate_system also starts a swing with
    //  skeleton_swing_begin, the same write the swing observer makes, so it stays where its writes are read on the main thread
    zox_system_1(
        item_activate_system,
        zoxp_spawn,
        [in] timers.Activate,
        [in] items.Quantity,
        [none] ItemBlock
    );
    // worker: asks for a swing with the ItemSwingAsked tag, one observer answers it at the merge (eve/swing.c)
    zox_system(
        item_swing_system,
        zoxp_update,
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
