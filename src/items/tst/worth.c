// tst: item_worth, an item's worth comes from what it is (fun/worth.c), bare items: the rarer what it's made of the more, its own or its
//  block's, what does more is worth more, a coin its level's. No price is checked, those are design
//  - run: bash bsh/tst.sh item_worth
static entity zox_tst_worth_item(ecs* world) {
    const entity e = zox_new();
    zox_add(e, Item);
    return e;
}

static byte zox_tst_item_worth_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_item_worth_check(ecs* world) {
    const entity common = zox_tst_worth_item(world), plain = zox_tst_worth_item(world), heals = zox_tst_worth_item(world), strong = zox_tst_worth_item(world);
    const entity mild = zox_tst_worth_item(world), fierce = zox_tst_worth_item(world), block = zox_new(), of_block = zox_tst_worth_item(world);
    const entity skills[] = { zox_new(), zox_new() };
    uint last = item_worth(world, plain);
    zox_tst_check(last > 0, "a plain item is worth nothing");
    for (byte r = 0; r < 5; r++) {
        const entity e = zox_tst_worth_item(world);
        zox_add_id(e, rarity_tag(r));
        const uint worth = item_worth(world, e);
        zox_tst_check(r ? worth > last : worth == last, "rarity [%i] is worth [%u], the one under it [%u]", r, worth, last);
        last = worth;
        zox_delete(e);
    }
    // made of its block: a rare block's item as a rare one
    zox_add(common, Epic);
    zox_add(block, Epic);
    zox_set_link(world, of_block, BlockLink, block);
    zox_tst_check(item_worth(world, of_block) == item_worth(world, common), "a rare block's item isn't worth its rarity");
    // what it does
    zox_setv(heals, ConsumeValue, 50);
    zox_tst_check(item_worth(world, heals) > item_worth(world, plain), "what heals is worth no more than what doesn't");
    const entity stat = zox_new();
    zox_add(stat, Stat);
    zox_setv(stat, StatValue, 3);
    zox_set_parent(world, stat, strong);
    zox_tst_check(item_worth(world, strong) > item_worth(world, plain), "what adds to a stat is worth no more than what doesn't");
    zox_setv(skills[0], SkillDamageMax, 2);
    zox_setv(skills[1], SkillDamageMax, 20);
    zox_link(world, mild, WieldSkill, skills[0]);
    zox_link(world, fierce, WieldSkill, skills[1]);
    zox_tst_check(item_worth(world, fierce) > item_worth(world, mild), "a fiercer weapon is worth no more");
    // a coin by its level alone, however rare its metal
    uint coins[3];
    for (byte i = 0; i < 3; i++) {
        const entity e = zox_tst_worth_item(world);
        zox_add(e, Coin);
        zox_add(e, Legendary);
        zox_setv(e, ByteValue, i + 1);
        coins[i] = item_worth(world, e);
        zox_delete(e);
    }
    zox_tst_check(coins[0] == 1 && coins[1] > coins[0] && coins[2] / coins[1] == coins[1], "coins are worth [%u] [%u] [%u]", coins[0], coins[1], coins[2]);
    const entity made[] = { common, plain, heals, strong, mild, fierce, block, of_block, skills[0], skills[1] };
    for (uint i = 0; i < sizeof(made) / sizeof(*made); i++) {
        zox_delete(made[i]);
    }
}
