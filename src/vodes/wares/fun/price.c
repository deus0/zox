// what a ware costs, all of it, in the realm's basest coins
uint ware_price(ecs* world, entity ware) {
    return item_worth(world, zox_get_link(world, ware, ItemLink)) * zox_getv(ware, Quantity);
}

static void coins_text(uint coins, char* text, size_t size) {
    snprintf(text, size, "%u coin%s", coins, coins == 1 ? "" : "s");
}

// what's said of it: "3 cookie, 9 coins"
void ware_price_text(ecs* world, entity ware, char* text, size_t size) {
    const byte count = zox_getv(ware, Quantity);
    char shown[64], many[8] = "", coins[32];
    if (count > 1) {
        snprintf(many, sizeof(many), "%i ", count);
    }
    coins_text(ware_price(world, ware), coins, sizeof(coins));
    snprintf(text, size, "%s%s, %s", many, name_text(zox_getv(zox_get_link(world, ware, ItemLink), ZoxName), shown, sizeof(shown)), coins);
}
