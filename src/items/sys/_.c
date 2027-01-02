#include "activate.c"
#include "swing.c"
#include "death.c"
#include "state.c"
#include "../eve/quantity_zero.c"

void zox_systems_items(ecs* world) {
    // worker: plans its block's place and asks for the swing (ItemSwingAsked). After zoxp_update's barrier: which way its user
    //  looks is written there, its camera's ray (camera_ray_system)
    zox_system(
        item_activate_system,
        zoxp_contacts,
        [in] timers.Activate,
        [in] items.Quantity,
        [none] ItemBlock
    );
    // worker: asks for a swing with the ItemSwingAsked tag too, one observer answers it at the merge (eve/swing.c)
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
