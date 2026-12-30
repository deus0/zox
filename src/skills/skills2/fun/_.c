// a skill's body by its user, its game's to make: 0 if it can't
entity (*spawn_summoned2)(ecs*, entity skill, entity user, float2 position) = NULL;

// a skill summons from now on, this many at once
void summon2_skill(ecs* world, entity skill, byte count, float tether) {
    zox_add(skill, SkillSummons);
    zox_setv(skill, SkillCount, count);
    zox_setv(skill, SkillTether, tether);
}

static entity summon2_at(ecs* world, entity skill, entity user, float2 position) {
    const entity e = spawn_summoned2(world, skill, user, position);
    if (e) {
        zox_add(e, Summoned2);
        zox_link(world, e, SummonedBy, skill);
    }
    return e;
}

// one more by its user, a tile off where it's open
static void summon2(ecs* world, entity skill, entity user, float tile) {
    const float angle = randf() * 2 * (float) M_PI;
    const float2 at = zox_getv(user, Position2), way = find_way2(world, user, (float2) { cosf(angle), sinf(angle) }, 0);
    summon2_at(world, skill, user, (float2) { at.x + way.x * tile, at.y + way.y * tile });
}

// a skill raises who its user kills from now on, this many up at once, each for so many seconds
void raise2_skill(ecs* world, entity skill, byte count, float seconds) {
    zox_setv(skill, SkillRaises, seconds);
    zox_setv(skill, SkillCount, count);
}

// user killed one that was at position: its skill that raises has it up again there, 0 with none or with all it can have up
entity raise2(ecs* world, entity user, float2 position) {
    zox_each_child(world, user, zox_id(Skill), skill) {
        if (!spawn_summoned2 || !zox_has(skill, SkillRaises)) {
            continue;
        }
        int count = 0;
        iter it = zox_each_id(world, zox_id(Summoned2));
        while (zox_each_next(it)) {
            for (int i = 0; i < it.count; i++) {
                count += zox_get_link(world, it.entities[i], SummonedBy) == skill && !zox_has(it.entities[i], Dead);
            }
        }
        const entity e = count < zox_getv(skill, SkillCount) ? summon2_at(world, skill, user, position) : 0;
        if (e) {
            zox_setv(e, DestroyInTime, zox_getv(skill, SkillRaises));
            return e;
        }
    }
    return 0;
}
