#include "drop.c"
#include "give.c"
#include "wield.c"

void zox_events_actions(ecs* world) {
    zox_on_add(give_app_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(give_arg_event, [none] args.ArgInvoke);
    zox_on_add(actionbar_wield_event, [none] slots.DataDirty, [none] slots.Slot);
    zox_on_add(held_wield_event, [none] slots.DataDirty, [none] parts.HeldSlot);
    zox_observer(wield_mark_event, EcsOnSet, [in] bones.SwingMark, [none] bones.Skeleton);
    zox_on_add(drop_pressed_event, [none] pickups.ActionDrop, [none] inputs.KeyDown);
}
