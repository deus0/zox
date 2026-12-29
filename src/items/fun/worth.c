// What an item is worth, in the realm's basest coins, worked out from what it is, never kept on it: a kind's base and what it
//  does (worth_does), doubled for each rarity up what it's made of is (item_rarity)
//  - a coin is worth its level's, coin_step of the one under it
//  - who's asking changes what they'd give, not this: a factor of their own on it
#define worth_plain 1           // anything with no more to it, the ground's blocks
#define worth_made 3            // a block somebody made, stood facing a way (BlockFacing)
#define worth_worn 5            // worn or held
#define worth_heal 0.2f         // each point a consumable restores
#define worth_harm 2.0f         // each point of damage it does at most
#define worth_stat 3.0f         // each point it adds to its wearer's stats
#define coin_step 10

static uint coin_worth(byte level) {
    uint worth = 1;
    for (byte i = 1; i < level; i++) {
        worth *= coin_step;
    }
    return worth;
}

// how rare what it's made of is: its own (a metal's, a dye's), else its block's
static byte item_rarity(ecs* world, entity item) {
    const entity block = zox_get_link(world, item, BlockLink);
    const byte own = rarity_level(world, item), its_block = zox_valid(block) ? rarity_level(world, block) : 0;
    return own > its_block ? own : its_block;
}

// a skill's damage at most: a weapon's, a turret's own
static float skill_harm(ecs* world, entity e) {
    return zox_valid(e) && zox_has(e, SkillDamageMax) ? zox_getv(e, SkillDamageMax) : 0;
}

// the points it adds to a wearer's stats
static float worn_stats(ecs* world, entity item) {
    float points = 0;
    zox_each_child(world, item, zox_id(Stat), stat) {
        points += zox_getv(stat, StatValue);
    }
    return points;
}

static float worth_does(ecs* world, entity item) {
    const entity block = zox_get_link(world, item, BlockLink), block_skill = zox_valid(block) ? zox_get_child_by_id(world, block, zox_id(Skill)) : 0;
    const float base = zox_has(item, SlotType) ? worth_worn : zox_valid(block) && zox_has(block, BlockFacing) ? worth_made : worth_plain;
    const float heals = zox_has(item, ConsumeValue) ? fabsf(zox_getv(item, ConsumeValue)) : 0;
    const float harms = skill_harm(world, zox_get_link(world, item, WieldSkill)) + skill_harm(world, block_skill);
    return base + heals * worth_heal + harms * worth_harm + worn_stats(world, item) * worth_stat;
}

// one of a realm's item
uint item_worth(ecs* world, entity item) {
    if (zox_has(item, Coin)) {
        return coin_worth(zox_getv(item, ByteValue));
    }
    return (uint) ceilf(worth_does(world, item) * (1 << item_rarity(world, item)));
}
