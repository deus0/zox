// a realm's debuffs (burn, poison): prefabs (variants of prefab_burn, prefab_poison) its children, with their own
//  Damage, Rate (a second), DamageTime (0 lasts) and Color; skills link the ones they put on who they hit (OnHitLinks:
//  shoot's burn) or touch (an aura's poison)
entity spawn_realm_debuff(ecs* world, entity realm, entity prefab, const char* name, float damage, float rate, double time, color c) {
    const entity e = zox_prefab_variant(world, prefab);
    zox_set_unique_name(e, name);
    zox_setv(e, Damage, damage);
    zox_setv(e, Rate, rate);
    zox_setv(e, DamageTime, time);
    zox_setv(e, Color, c);
    zox_set_parent(world, e, realm);
    return e;
}

// a realm's debuff that harms no one: it multiplies a stat of who it's on (its realm's: StatLink, StatMultiplier)
entity spawn_realm_debuff_stat(ecs* world, entity realm, const char* name, entity stat, float multiplier, double time, color c) {
    const entity e = spawn_realm_debuff(world, realm, prefab_debuff, name, 0, 1, time, c);
    zox_link(world, e, StatLink, stat);
    zox_setv(e, StatMultiplier, multiplier);
    return e;
}

// an instance of a debuff on who it's put, from a skill's user (neither for one born with it), for its DamageTime
entity spawn_debuff(ecs* world, entity prefab, entity target, entity user, entity skill) {
    zox_instance(prefab);
    zox_name("debuff");
    zox_setv(e, DestroyInTime, zox_getv(prefab, DamageTime));
    zox_set_parent(world, e, target);
    if (user) {
        zox_link(world, e, Spawner, user);
    }
    if (skill) {
        zox_link(world, e, Skill, skill);
    }
    return e;
}

// a skill's hit puts its debuffs on who it hit; hit again, the same one starts over
void skill_on_hit(ecs* world, entity skill, entity user, entity target) {
    if (!zox_valid(skill) || !zox_valid(target) || zox_has(target, Dead) || combat_allies(world, user, target)) {
        return;
    }
    zox_each_link(world, skill, OnHitLinks, prefab) {
        entity active = 0;
        iter children = zox_children(world, target);
        while (zox_children_next(children)) {
            for (int i = 0; i < children.count; i++) {
                const entity child = children.entities[i];
                if (zox_is_instance_of(child, prefab) &&
                    zox_get_link(world, child, Skill) == skill) {
                    active = child;
                    break;
                }
            }
            if (active) {
                zox_children_end(children);
                break;
            }
        }
        if (active) {
            zox_setv(active, DestroyInTime, zox_getv(prefab, DamageTime));
        } else {
            spawn_debuff(world, prefab, target, user, skill);
        }
    }
}

// a skill hits a character, however it got there: its damage, then what it puts on who it hits. 0 for one it can't hurt
byte skill_hit_character(ecs* world, entity skill, entity user, entity hit, float damage, float3 way) {
    if (!damage_character(world, user, hit, skill, damage, way)) {
        return 0;
    }
    skill_on_hit(world, skill, user, hit);
    if (zox_has(skill, SkillSlows) && zox_has(hit, CharacterSpeed) && !zox_has(hit, Dead)) {
        slow_character2(world, hit, zox_getv(skill, SkillSlows));
    }
    return 1;
}

// a skill's own damage, rolled for its user, on who it hits
byte skill_hit(ecs* world, entity skill, entity user, entity hit, float3 way) {
    const float damage = get_skill_damage(world, skill, user, zox_getv(skill, SkillDamage), zox_getv(skill, SkillDamageMax));
    return skill_hit_character(world, skill, user, hit, damage, way);
}
