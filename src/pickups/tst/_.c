#include "dropper.c"
#include "drop.c"
#include "timing.c"
#include "pickup_taken.c"
#include "two_pickers.c"
#include "vox_item.c"
#include "npc_one_drop.c"
#include "body_drops.c"
#include "loot_kill.c"

void zox_tsts_pickups(ecs* world) {
    zox_tsts_pickup_timing(world);
    zox_tsts_pickup_dropper(world);
    zox_tsts_pickup_delay(world);
    zox_tsts_coin_drop(world);
    zox_tsts_dropped_vox_item(world);
    zox_tsts_pickup_taken(world);
    zox_tsts_pickup_two_pickers(world);
    zox_tsts_npc_one_drop(world);
    zox_tsts_body_drops(world);
    zox_tsts_loot_kill(world);
}
