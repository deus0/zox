// quest rewards
//  - a realm quest rewards QuestRewardCount of its QuestRewardLink item, given after it's handed in (reward_quest), its
//      ExperienceValue in xp (the character's soul) and QuestCoins of its QuestCoinLink coin item
//  - the find quest's (FindQuest) are given as it's done (eve/found_town.c)

// gives a character count of a realm item, the actionbar first; with both full it drops at its feet
static byte give_item(ecs* world, entity character, entity item, byte count) {
    if (add_item_to_slot_manager(world, zox_get_child_by_id(world, character, zox_id(Actionbar)), character, item, count) ||
        add_item_to_slot_manager(world, zox_get_child_by_id(world, character, zox_id(Inventory)), character, item, count))
    {
        return 1;
    }
    if (!zox_has(character, Position3D)) {
        return 0;
    }
    const entity pickup = spawn_item_world_from_meta(world, zox_get_link(world, character, RealmLink),
        zox_get_link(world, character, TerrainLink), item, zox_getv(character, Position3D), item_pickup_scale);
    zox_setv(pickup, Quantity, count);
    return 1;
}

// gives a character its quest's reward (its realm quest's, a user quest is an instance of it)
static void give_quest_reward(ecs* world, entity character, entity quest) {
    const entity item = zox_get_link(world, quest, QuestRewardLink);
    const byte count = zox_has(quest, QuestRewardCount) ? zox_getv(quest, QuestRewardCount) : 0;
    if (!zox_valid(item) || !count || !give_item(world, character, item, count)) {
        return;
    }
    // its log says so
    char format[32];
    snprintf(format, sizeof(format), "Reward: %i %%s", count);
    game_log_add_name(world, character, zox_id(GameLogQuest), format, item);
}

// a character's quest pays its xp and coins (its realm quest's), its log says so
static void give_quest_pay(ecs* world, entity character, entity quest) {
    const float xp = zox_has(quest, ExperienceValue) ? zox_getv(quest, ExperienceValue) : 0;
    const byte coins = zox_has(quest, QuestCoins) ? zox_getv(quest, QuestCoins) : 0;
    const entity soul = zox_get_child_by_id(world, character, zox_id(StatSoul));
    const byte paid_xp = xp > 0 && zox_valid(soul);
    if (paid_xp) {
        zox_getm(soul, ExperienceValue)->value += xp;
        zox_add(soul, Dirty);
        zox_add(soul, DataDirty);
    }
    const entity coin = zox_get_link(world, quest, QuestCoinLink);
    const byte paid_coins = coins && zox_valid(coin) && give_item(world, character, coin, coins);
    if (paid_xp || paid_coins) {
        char text[64];
        snprintf(text, sizeof(text), "Reward: %i xp, %i coins", paid_xp ? (int) xp : 0, paid_coins ? coins : 0);
        game_log_add(world, character, zox_id(GameLogQuest), text, quest);
    }
}

byte request_quest_handin(ecs* world, entity character, entity user_quest) {
    if (!zox_valid(user_quest) || zox_get_parent(world, user_quest) != character ||
        zox_has(user_quest, QuestHandedin) || zox_has(user_quest, QuestHandinRequested)) {
        return 0;
    }
    zox_add(user_quest, QuestHandinRequested);
    return 1;
}

// asks for a quest's reward: once, handed in or asked to be
byte request_quest_reward(ecs* world, entity character, entity user_quest) {
    if (!zox_valid(user_quest) || zox_get_parent(world, user_quest) != character || zox_has(user_quest, QuestRewarded)) {
        return 0;
    }
    zox_add(user_quest, QuestRewardRequested);
    return 1;
}

// Execute once per quest in the writable phase so later grants see slots used by earlier ones.
static void hand_in_quest(ecs* world, entity user_quest) {
    const entity character = zox_get_parent(world, user_quest);
    if (!zox_valid(character) || zox_has(user_quest, QuestHandedin)) {
        return;
    }
    zox_add(user_quest, QuestHandedin);
    if (zox_has(user_quest, CollectQuest)) {
        take_user_items(world, character, get_quest_item(world, user_quest), zox_getv(user_quest, QuestTarget));
    }
    game_log_add_name(world, character, zox_id(GameLogQuest), "Quest done: %s", user_quest);
    spawn_jingle(world, jingle_quest_handed_in);
}

// a handed in quest gives its reward and pay, once
static void reward_quest(ecs* world, entity user_quest) {
    const entity character = zox_get_parent(world, user_quest), quest = zox_get_prefab(world, user_quest);
    if (!zox_valid(character) || !zox_valid(quest) || !zox_has(user_quest, QuestHandedin) || zox_has(user_quest, QuestRewarded)) {
        return;
    }
    zox_add(user_quest, QuestRewarded);
    give_quest_reward(world, character, quest);
    give_quest_pay(world, character, quest);
}
