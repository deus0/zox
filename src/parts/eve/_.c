#include "stats.c"

void zox_events_parts(ecs* world) {
    zox_observer(part_slot_data_changed, EcsOnAdd, [none] (slots.DataLink, *), [none] parts.BodySlot);
    zox_observer(part_slot_data_changed, EcsOnAdd, [none] (slots.DataLink, *), [none] parts.EquipSlot);
    zox_observer(part_slot_data_removed, EcsOnRemove, [none] (slots.DataLink, *), [none] parts.BodySlot);
    zox_observer(part_slot_data_removed, EcsOnRemove, [none] (slots.DataLink, *), [none] parts.EquipSlot);
    // gear's stats on its wearer: equipped, taken off
    zox_observer(equip_stats_added, EcsOnAdd, [none] (slots.DataLink, *), [none] parts.EquipSlot);
    zox_observer(equip_stats_removed, EcsOnRemove, [none] (slots.DataLink, *), [none] parts.EquipSlot);
}
