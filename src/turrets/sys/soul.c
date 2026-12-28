// A turret's xp or level changed (its soul's DataDirty): kept in its block, its damage and health its level's
//  - after the frame's kills and levels (stats, on the main thread before it): an event heard the first of the two alone
static void turret_soul_changed(ecs* world, entity turret, float level, float experience) {
    const entity block = zox_get_link(world, turret, BlockLink);
    turret_data data = turret_data_of(world, turret);
    const float more = turret_health(world, block, level) - turret_health(world, block, data.level);
    data.level = level;
    data.experience = experience;
    turret_data_keep(world, turret, data);
    turret_set_damage(world, zox_get_child_by_id(world, turret, zox_id(Skill)), zox_get_link(world, block, TurretSkillLink), level);
    zox_getm(turret, StatValue)->value += more;
}

void turret_soul_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(StatValue);
    zox_sys_in(ExperienceValue);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(StatValue, level);
        zox_sys_i(ExperienceValue, experience);
        turret_soul_changed(world, zox_get_parent(world, e), level->value, experience->value);
    }
    zox_sys_on_end();
} zoxd_system(turret_soul_system);
