#include "stats.c"
#include "block_res.c"
#include "genome.c"

void zox_events_parts(ecs* world) {
    zox_observer(part_slot_data_changed, EcsOnAdd, [none] (slots.DataLink, *), [none] parts.BodySlot);
    zox_observer(part_slot_data_changed, EcsOnAdd, [none] (slots.DataLink, *), [none] parts.EquipSlot);
    zox_observer(part_slot_data_removed, EcsOnRemove, [none] (slots.DataLink, *), [none] parts.BodySlot);
    zox_observer(part_slot_data_removed, EcsOnRemove, [none] (slots.DataLink, *), [none] parts.EquipSlot);
    zox_on_add(parts_block_res_changed, [none] models.SettingBlockRes, [none] core.Dirty);
    // a model under a realm's item is a prefab too (a finger's)
    zox_observer(part_refine_event, EcsOnSet, [in] parts.RefinePart, [in] chunks.NodeDepth, [none] ?Prefab);
    zox_observer(body_genome_event, EcsOnSet, [none] genetics.Genome);
    // gear's stats on its wearer: equipped, taken off
    zox_observer(equip_stats_added, EcsOnAdd, [none] (slots.DataLink, *), [none] parts.EquipSlot);
    zox_observer(equip_stats_removed, EcsOnRemove, [none] (slots.DataLink, *), [none] parts.EquipSlot);
}
