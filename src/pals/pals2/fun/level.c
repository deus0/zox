#define pal2_level_gain 0.1f        // more health and damage a level past its first

// a summoner's level, from all the experience it's had
int pal2_level(ecs* world, entity summoner) {
    float has = zox_has(summoner, ExperienceValue) ? zox_getv(summoner, ExperienceValue) : 0, needs = zox_experience_max_start;
    int level = 1;
    while (has >= needs) {
        has -= needs;
        needs = experience_max_next(needs);
        level++;
    }
    return level;
}

// times its kind's health and damage
float pal2_level_times(int level) {
    return 1 + pal2_level_gain * (level - 1);
}

// one that's out is this many times as strong as it was
static void pal2_raise(ecs* world, entity e, float times) {
    const entity health = zox_get_child_by_id(world, e, zox_id(StatHealth));
    if (zox_valid(health)) {
        const float more = zox_getv(health, StatValueMax) * (times - 1);
        zox_getm(health, StatValueMax)->value += more;
        zox_getm(health, StatValue)->value += more;
        zox_add(health, Dirty);
    }
    zox_each_child(world, e, zox_id(Skill), skill) {
        if (zox_has(skill, SkillDamage) && zox_has(skill, SkillDamageMax)) {
            zox_setv(skill, SkillDamage, zox_getv(skill, SkillDamage) * times);
            zox_setv(skill, SkillDamageMax, zox_getv(skill, SkillDamageMax) * times);
        }
    }
}

// experience for a pal's summoner. Returns its level if it's a new one, all its pals raised, else 0
int pal2_learn(ecs* world, entity pal, float xp) {
    const entity summoner = zox_get_link(world, pal, SummonedBy);
    if (!zox_valid(summoner) || !zox_has(summoner, ExperienceValue) || xp <= 0) {
        return 0;
    }
    const int before = pal2_level(world, summoner);
    zox_getm(summoner, ExperienceValue)->value += xp;      // at once: two may die in a frame
    zox_add(summoner, DataDirty);
    const int level = pal2_level(world, summoner);
    if (level == before) {
        return 0;
    }
    iter it = zox_each_id(world, zox_id(Summoned2));
    while (zox_each_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_get_link(world, it.entities[i], SummonedBy) == summoner && !zox_has(it.entities[i], Dead)) {
                pal2_raise(world, it.entities[i], pal2_level_times(level) / pal2_level_times(before));
            }
        }
    }
    return level;
}
