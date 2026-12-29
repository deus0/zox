#include "price.c"
#include "carried.c"
#include "talk.c"

void zox_events_wares(ecs* world) {
    zox_on_add(ware_looked_event, [none] (wares.WareLook, *));
    zox_on_unlink(ware_unlooked_event, WareLook);
    zox_on_add(ware_carried_event, [none] (actions.CarryLink, *));
    zox_on_unlink(ware_let_go, CarryLink);
    zox_on_add(ware_carrier_died_event, [none] (actions.CarryLink, *), [none] core.Dead);
    zox_on_add(carry_bar_event, [none] actions_ui.MenuActions);
    zox_on_add(ware_talk_event, [none] nodes.NodeRun, [none] core.Begin);
}
