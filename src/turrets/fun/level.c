#define turret_level_gain 0.1f      // more of its kind's damage and health a level past its first

static inline float turret_level_times(float level) {
    return 1 + turret_level_gain * (level - 1);
}

// its level's damage, of its kind's skill
static void turret_set_damage(ecs* world, entity skill, entity kind, float level) {
    const float times = turret_level_times(level);
    zox_setv(skill, SkillDamage, zox_getv(kind, SkillDamage) * times);
    zox_setv(skill, SkillDamageMax, zox_getv(kind, SkillDamageMax) * times);
}

// its block's health at a level
static float turret_health(ecs* world, entity block, float level) {
    return (zox_has(block, BlockHealth) ? zox_getv(block, BlockHealth).y : 1) * turret_level_times(level);
}

// whose side it's on (AllyLink, a pal's rule): its placer's, whichever character is theirs now, no one's while they're out
static void turret_side(ecs* world, entity e, byte placer) {
    const entity player = placer && placer <= players_playing ? zox_players[placer - 1] : 0;
    const entity character = zox_valid(player) ? zox_get_link(world, player, CharacterLink) : 0;
    if (zox_valid(character)) {
        zox_set_link(world, e, AllyLink, character);
    }
}
