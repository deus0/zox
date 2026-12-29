// A shop: its merchant's wares on the ground floor, their home over it, a cellar of stock under it (doc/design/shops.md)
//  - build_shop in place of build_home for a home_types' shop, half shop_half_wide across, shop_half_deep_least or more deep
//  - its front: open windows either side of its door with stands behind them, a striped awning over all of it, lanterns,
//    flowers, a sign of what it is over the awning and one with its merchant's name by the door
//  - inside: stands down its sides and in its middle, a counter across its back with a way round it at one end, its merchant
//    behind it (shop_merchant_block)
//  - its stairs along its back wall, up over down: both flights in one well, climbing the same way
#define shop_half_wide 5
#define shop_half_deep_least 5
#define shop_counter_back 4     // columns from its back wall to its counter, its merchant between it and the stairs
#define shop_stock_most 8       // stacks of crates and barrels in its cellar

static inline int shop_counter_at(int z) {
    return shop_counter_back - z;
}

// where its merchant stands, over the floor (world blocks)
static inline int3 shop_merchant_block(const TownHome* h) {
    const int2 at = int2_add(h->center, build_turn(h->facing, 0, shop_counter_at(home_half_local(h).y) - 1));
    return (int3) { at.x, h->floor + 2, at.y };
}

// a pair of pieces, one either side
static inline void build_pair(Building* b, int3 at, int2 way, ushort block, ushort filler) {
    build_single(b, at, way, block, filler);
    build_single(b, (int3) { -at.x, at.y, at.z }, (int2) { -way.x, way.y }, block, filler);
}

static inline void build_shop_front(Building* b, int x, int z, const HomeBlocks* blocks) {
    const int2 out = { 0, 1 };
    for (int i = 2; i < x; i++) {
        build_pair(b, (int3) { i, 3, z }, out, blocks->shop_window, blocks->filler);
        build_pair(b, (int3) { i, 4, z }, out, blocks->shop_window, blocks->filler);
        build_pair(b, (int3) { i, 2, z + 1 }, out, i % 2 ? blocks->crate : blocks->flowers, blocks->filler);
    }
    for (int i = -x; i <= x; i++) {
        build_single(b, (int3) { i, 5, z + 1 }, out, blocks->awning, blocks->filler);
        build_single(b, (int3) { i, 5, z + 2 }, out, blocks->awning_edge, blocks->filler);
    }
    build_pair(b, (int3) { x, 3, z + 1 }, out, blocks->lantern, blocks->filler);
    build_single(b, (int3) { -1, 4, z + 1 }, out, blocks->lantern, blocks->filler);
    build_single(b, (int3) { 0, 7, z + 1 }, out, blocks->shop_sign, blocks->filler);
    build_pair(b, (int3) { 2, 7, z }, out, blocks->window, blocks->filler);
    build_pair(b, (int3) { 3, 7, z }, out, blocks->window, blocks->filler);
    build_pair(b, (int3) { 2, 6, z + 1 }, out, blocks->flowers, blocks->filler);
    build_pair(b, (int3) { 3, 6, z + 1 }, out, blocks->flowers, blocks->filler);
    if (z > x) {    // its gable's over its door, not its roof (build_home_roof)
        build_single(b, (int3) { 0, 10, z }, out, blocks->window, blocks->filler);
    }
}

// the wares' floor: stands behind its windows and in its middle, shelves down its sides, its counter, more shelves behind it
static inline void build_shop_floor(Building* b, int x, int z, const HomeBlocks* blocks) {
    const int counter = shop_counter_at(z);
    for (int i = 2; i < x; i += 2) {
        build_pair(b, (int3) { i, 2, z - 1 }, (int2) { 0, 1 }, blocks->stand, blocks->filler);
    }
    for (int k = counter + 2; k < z - 1; k++) {
        build_pair(b, (int3) { x - 1, 2, k }, (int2) { -1, 0 }, blocks->display, blocks->filler);
        build_pair(b, (int3) { x - 1, 3, k }, (int2) { -1, 0 }, blocks->display, blocks->filler);
    }
    for (int k = counter + 3; k < z - 2; k += 2) {
        build_pair(b, (int3) { 2, 2, k }, (int2) { 0, 1 }, blocks->stand, blocks->filler);
    }
    for (int i = 1 - x; i <= x - 3; i++) {
        build_single(b, (int3) { i, 2, counter }, (int2) { 0, 1 }, blocks->counter, blocks->filler);
    }
    build_single(b, (int3) { 1, 3, counter }, (int2) { 0, -1 }, blocks->till, blocks->filler);
    build_single(b, (int3) { 1 - x, 3, counter }, (int2) { 0, 1 }, blocks->table_lamp, blocks->filler);
    for (int i = 1 - x; i <= -2; i++) {
        build_single(b, (int3) { i, 2, 1 - z }, (int2) { 0, 1 }, blocks->display, blocks->filler);
        build_single(b, (int3) { i, 3, 1 - z }, (int2) { 0, 1 }, blocks->display, blocks->filler);
    }
    build_single(b, (int3) { -3, 4, 1 - z }, (int2) { 0, 1 }, blocks->lantern, blocks->filler);
    for (int side = -1; side <= 1; side += 2) {
        build_single(b, (int3) { side * (x - 1), 4, counter + 2 }, (int2) { -side, 0 }, blocks->lantern, blocks->filler);
        build_single(b, (int3) { side * (x - 1), 4, z - 2 }, (int2) { -side, 0 }, blocks->lantern, blocks->filler);
    }
}

// a flight along its back wall, up from its foot at the wall x - 2 to a floor's block at top, that floor open over it
static inline void build_shop_stairs(Building* b, int x, int z, int top, const HomeBlocks* blocks) {
    build_box(b, (int3) { x - 1 - home_stairs, top, 1 - z }, (int3) { x - 2, top, 1 - z }, 0);
    for (int i = 0; i < home_stairs; i++) {
        build_single(b, (int3) { x - 2 - i, top - home_stairs + 1 + i, 1 - z }, (int2) { 1, 0 }, blocks->stairs, blocks->filler);
    }
}

// its merchant's home, a floor block at y: a bed and its table, a table with stools round it, their books
static inline void build_shop_home(Building* b, int x, int z, int y, const HomeBlocks* blocks) {
    const int2 out = { 0, 1 };
    build_home_beds(b, (int3) { x - 1, y + 1, z - 1 }, -1, 1, blocks, blocks->table_lamp);
    for (int i = 0; i < 4; i++) {
        build_single(b, (int3) { x - 1, y + 1 + i % 2, z - 1 - i / 2 }, (int2) { -1, 0 }, blocks->shelf, blocks->filler);
        const int2 beside = build_turn(i, 0, 1);
        build_single(b, (int3) { 1 + beside.x, y + 1, beside.y }, out, blocks->stool, blocks->filler);
    }
    build_single(b, (int3) { 1, y + 1, 0 }, out, blocks->table, blocks->filler);
    build_single(b, (int3) { 1, y + 2, 0 }, out, blocks->table_lamp, blocks->filler);
    build_single(b, (int3) { 1 - x, y + 1, 1 - z }, out, blocks->table, blocks->filler);
    build_single(b, (int3) { 1 - x, y + 2, 1 - z }, out, blocks->pot_plant, blocks->filler);
    build_single(b, (int3) { 1 - x, y + 1, -1 }, (int2) { 1, 0 }, blocks->crate, blocks->filler);
    build_single(b, (int3) { 1 - x, y + 1, -2 }, (int2) { 1, 0 }, blocks->barrel, blocks->filler);
    build_single(b, (int3) { 2 - x, y + 1, 1 - z }, out, blocks->shelf, blocks->filler);
    build_single(b, (int3) { 2 - x, y + 2, 1 - z }, out, blocks->shelf, blocks->filler);
    build_single(b, (int3) { x - 1, y + 1, -1 }, (int2) { -1, 0 }, blocks->table, blocks->filler);
    build_single(b, (int3) { x - 1, y + 2, -1 }, (int2) { -1, 0 }, blocks->table_lamp, blocks->filler);
    for (int k = -2; k <= 2; k += 2) {
        build_pair(b, (int3) { x, y + 2, k }, (int2) { 1, 0 }, blocks->window, blocks->filler);
    }
    build_single(b, (int3) { 0, y + 3, 1 - z }, out, blocks->lantern, blocks->filler);
    build_pair(b, (int3) { 2, y + 2, -z }, (int2) { 0, -1 }, blocks->window, blocks->filler);
}

// its cellar, its floor a level under its own: stacks of crates and barrels along its walls by its seed, lanterns over them
static inline void build_shop_cellar(Building* b, const TownHome* h, int x, int z, const HomeBlocks* blocks) {
    const int y = 1 - home_level_height;
    build_box(b, (int3) { -x, y, -z }, (int3) { x, 0, z }, blocks->wall);
    build_box(b, (int3) { 1 - x, y + 1, 1 - z }, (int3) { x - 1, 0, z - 1 }, 0);
    uint state = seed_stream(h->seed, 0x5348);
    for (int i = 0; i < shop_stock_most; i++) {
        const int side = i % 2 ? 1 : -1, at = z - 1 - i / 2 * 2;
        const byte tall = 1 + seed_next(&state) % 2;
        const ushort block = seed_next(&state) % 3 ? blocks->crate : blocks->barrel;
        for (int k = 0; k < tall && at > 2 - z; k++) {
            build_single(b, (int3) { side * (x - 1), y + 1 + k, at }, (int2) { -side, 0 }, block, blocks->filler);
        }
    }
    build_single(b, (int3) { 0, y + 1, z - 1 }, (int2) { 0, 1 }, blocks->barrel, blocks->filler);
    build_single(b, (int3) { -2, y + 3, z - 1 }, (int2) { 0, -1 }, blocks->lantern, blocks->filler);
    build_single(b, (int3) { -2, y + 3, 1 - z }, (int2) { 0, 1 }, blocks->lantern, blocks->filler);
    for (int side = -1; side <= 1; side += 2) {
        build_single(b, (int3) { side * (x - 1), y + 3, 0 }, (int2) { -side, 0 }, blocks->lantern, blocks->filler);
    }
}

// timber over its walls: posts at its corners, a beam round it at its upper floor, its upper walls pale between
static inline void build_shop_timber(Building* b, int x, int z, int floor, int top, const HomeBlocks* blocks) {
    const ushort pale = blocks->stone ? blocks->stone : blocks->wall;
    for (int end = -1; end <= 1; end += 2) {
        build_box(b, (int3) { -x, floor + 1, end * z }, (int3) { x, top - 1, end * z }, pale);
        build_box(b, (int3) { end * x, floor + 1, -z }, (int3) { end * x, top - 1, z }, pale);
    }
    for (int end = -1; end <= 1; end += 2) {
        build_box(b, (int3) { -x, floor, end * z }, (int3) { x, floor, end * z }, blocks->roof);
        build_box(b, (int3) { end * x, floor, -z }, (int3) { end * x, floor, z }, blocks->roof);
        for (int side = -1; side <= 1; side += 2) {
            build_box(b, (int3) { side * x, 2, end * z }, (int3) { side * x, top - 1, end * z }, blocks->roof);
        }
    }
}

static inline void build_shop(Building* b, const TownHome* h, const HomeBlocks* blocks, int3* glow) {
    const int2 half = home_half_local(h);
    const int x = half.x, z = half.y, top = h->height, upper = 1 + home_level_height;
    const HomeType* type = home_type(h->style);
    build_home_walls(b, h, blocks->wall, blocks);
    build_shop_cellar(b, h, x, z, blocks);
    build_shop_timber(b, x, z, upper, top, blocks);
    build_box(b, (int3) { 1 - x, upper, 1 - z }, (int3) { x - 1, upper, z - 1 }, blocks->roof);
    build_box(b, (int3) { 1 - x, 1, 1 - z }, (int3) { x - 1, 1, z - 1 }, blocks->roof);
    build_shop_stairs(b, x, z, 1, blocks);
    build_shop_stairs(b, x, z, upper, blocks);
    build_shop_floor(b, x, z, blocks);
    build_shop_home(b, x, z, upper, blocks);
    build_shop_front(b, x, z, blocks);
    build_home_sign(b, 1, z, h->name, blocks);
    const int ridge = top + build_home_roof(b, x, z, top, type, blocks->roof, blocks->stone ? blocks->stone : blocks->wall);
    *glow = (int3) { h->center.x, h->floor + ridge, h->center.y };
    if (blocks->glow) {
        build_box(b, (int3) { 0, ridge, 0 }, (int3) { 0, ridge, 0 }, blocks->glow);
    }
}
