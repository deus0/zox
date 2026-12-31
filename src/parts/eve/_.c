#include "stats.c"
#include "character_res.c"
#include "genome.c"
#include "settings.c"

void zox_events_parts(ecs* world) {
    zox_on_add(parts_settings_event, [none] settings.Settings, [none] core.Initialize);
    zox_on_add(parts_settings_on_dirty, [in] settings.SettingByte, [none] parts.SettingCharacterRes, [none] core.Dirty);
    zox_on_add(process_launch_parts, [none] args.ArgInvoke);
    zox_observer(part_slot_data_changed, EcsOnAdd, [none] (slots.DataLink, *), [none] parts.BodySlot);
    zox_observer(part_slot_data_changed, EcsOnAdd, [none] (slots.DataLink, *), [none] parts.EquipSlot);
    zox_observer(part_slot_data_removed, EcsOnRemove, [none] (slots.DataLink, *), [none] parts.BodySlot);
    zox_observer(part_slot_data_removed, EcsOnRemove, [none] (slots.DataLink, *), [none] parts.EquipSlot);
    zox_on_add(parts_character_res_changed, [none] parts.SettingCharacterRes, [none] core.Dirty);
    // a model under a realm's item is a prefab too (a finger's)
    zox_observer(part_refine_event, EcsOnSet, [in] parts.RefinePart, [in] chunks.NodeDepth, [none] ?Prefab);
    zox_observer(body_genome_event, EcsOnSet, [none] genetics.Genome);
    // gear's stats on its wearer: equipped, taken off
    zox_observer(equip_stats_added, EcsOnAdd, [none] (slots.DataLink, *), [none] parts.EquipSlot);
    zox_observer(equip_stats_removed, EcsOnRemove, [none] (slots.DataLink, *), [none] parts.EquipSlot);
}
