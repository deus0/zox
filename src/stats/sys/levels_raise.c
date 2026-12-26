// An npc above its kind's level by where it's met (LevelsRaise: npcs/sys/spawn.c): its own stats, copied from its prefab's as it
//  spawned, raised by that many as its kind's are made by level (npc_stat_start), once, shared out by its layout (fun/layout.c)
void levels_raise_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(LevelsRaise);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(LevelsRaise, raise);
        const float levels = raise->value;
        const StatLayout layout = stat_layout(zox_has(e, Seed) ? (uint) zox_getv(e, Seed) : 0);
        iter children = zox_children(world, e);
        while (zox_children_next(children)) {
            for (int j = 0; j < children.count; j++) {
                const entity stat = children.entities[j];
                if (!zox_has(stat, Stat) || !zox_has(stat, StatValue)) {
                    continue;
                }
                StatValue* value = zox_getm(stat, StatValue);
                if (zox_has(stat, StatState)) {     // health, energy, mana: still full
                    const float more = zox_has(stat, StatHealth) ? roundf(levels * layout.body * health_level_increase) :
                        levels * energy_level_increase;
                    zox_getm(stat, StatValueMax)->value += more;
                    value->value += more;
                } else if (zox_has(stat, StatLevel)) {
                    value->value += levels;
                } else if (zox_has(stat, StatSpeed)) {
                    const float scale = zox_has(stat, StatScaleAmount) ? zox_getv(stat, StatScaleAmount) : 0;
                    value->value = float_max(value->value, float_min(npc_speed_max, value->value + npc_attribute_at(levels * layout.quickness) * scale));
                } else if (zox_has(stat, StatIntelligence)) {
                    value->value += roundf(npc_attribute_at(levels * layout.mind));
                } else if (zox_has(stat, StatAgility)) {
                    value->value += roundf(npc_attribute_at(levels * layout.quickness));
                } else if (zox_has(stat, StatDamage)) {
                    value->value += levels * layout.strength * npc_damage_level_increase;
                }
            }
        }
        zox_remove(e, LevelsRaise);
    }
    zox_sys_on_end();
} zoxd_system(levels_raise_system);
