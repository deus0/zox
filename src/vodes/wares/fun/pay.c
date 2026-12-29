// Paying in a realm's coins: what a user has of them, and a price taken from them, the basest first, change given back
#define coins_max 8         // levels of coins a realm has at most

typedef struct {
    entity coin[coins_max];     // by level, the basest first; 0 for a level the realm has none of
    uint count[coins_max];      // how many of each the user has
    uint total;                 // what they're worth together
} purse;

purse user_purse(ecs* world, entity user, entity realm) {
    purse p = { 0 };
    zox_each_child(world, realm, zox_id(Coin), coin) {
        const byte level = zox_getv(coin, ByteValue);
        if (level && level <= coins_max) {
            p.coin[level - 1] = coin;
            p.count[level - 1] = count_user_items(world, user, coin);
            p.total += p.count[level - 1] * coin_worth(level);
        }
    }
    return p;
}

// a price out of what p has: how many of each coin go (below 0, come back as change). 0 if it hasn't enough
//  - worked out first, each coin's stacks changed once: a take and a give of the same coin in one frame lose one
byte purse_price(const purse* p, uint price, int* paid) {
    int left = (int) price;
    if (p->total < price) {
        return 0;
    }
    for (byte i = 0; i < coins_max; i++) {
        const int worth = (int) coin_worth(i + 1);
        const int needed = left > 0 ? (left + worth - 1) / worth : 0;
        paid[i] = needed < (int) p->count[i] ? needed : (int) p->count[i];
        left -= paid[i] * worth;
    }
    for (int i = coins_max - 1; i >= 0; i--) {
        const int worth = (int) coin_worth(i + 1), back = p->coin[i] ? -left / worth : 0;
        paid[i] -= back;
        left += back * worth;
    }
    return left == 0;
}

// a user pays a price, 0 (nothing taken) if they can't
byte user_pay(ecs* world, entity user, entity realm, uint price) {
    const purse p = user_purse(world, user, realm);
    int paid[coins_max] = { 0 };
    if (!purse_price(&p, price, paid)) {
        return 0;
    }
    for (byte i = 0; i < coins_max; i++) {
        if (paid[i] > 0) {
            take_user_items(world, user, p.coin[i], paid[i]);
        } else if (paid[i] < 0) {
            give_or_drop_item(world, user, p.coin[i], -paid[i]);
        }
    }
    return 1;
}
