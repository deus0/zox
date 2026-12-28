// tst: loot_roll, a group gives its loots by their chances (fun/roll.c loot_roll), bare items, 300 seeds
//  - a loot at 0 never comes, at 100 always, at 50 some of the time, 1 up to its quantity, both ends of it
//  - of one of many (LootOne) one comes each time, each of them at times, the one with no share never
//  - the same seed gives the same, another seed another, and a loot added at the end changes none before it
//  - run: bash bsh/tst.sh loot_roll
#define zox_tst_loot_seeds 300
#define zox_tst_loot_quantity 3
static entity zox_tst_loot_all, zox_tst_loot_one, zox_tst_loot_items[4];
static const byte zox_tst_loot_chances[] = { 0, 100, 50 };

static byte zox_tst_loot_roll_ready(ecs* world) {
    const entity realm = zox_new();
    zox_tst_loot_all = spawn_loot_group(world, realm, "fixture all");
    zox_tst_loot_one = spawn_loot_group(world, realm, "fixture one");
    zox_add(zox_tst_loot_one, LootOne);
    for (byte i = 0; i < 4; i++) {
        zox_tst_loot_items[i] = zox_new();
    }
    for (byte i = 0; i < 3; i++) {
        spawn_loot(world, zox_tst_loot_all, zox_tst_loot_items[i], zox_tst_loot_chances[i], zox_tst_loot_quantity);
        spawn_loot(world, zox_tst_loot_one, zox_tst_loot_items[i], zox_tst_loot_chances[i], 1);
    }
    return 1;
}

// how many of an item a seed gives, 0 none
static int zox_tst_loot_count(const LootItem_array_d* loot, entity item) {
    int count = 0;
    for (size_t i = 0; i < loot->size; i++) {
        count += loot->data[i].item == item ? loot->data[i].quantity : 0;
    }
    return count;
}

// is a the start of b
static byte zox_tst_loot_starts(const LootItem_array_d* a, const LootItem_array_d* b) {
    byte same = a->size <= b->size;
    for (size_t i = 0; same && i < a->size; i++) {
        same = a->data[i].item == b->data[i].item && a->data[i].quantity == b->data[i].quantity;
    }
    return same;
}

static void zox_tst_loot_roll_check(ecs* world) {
    int came[3] = { 0 }, picked[3] = { 0 }, quantities[zox_tst_loot_quantity + 1] = { 0 }, bad = 0, not_one = 0, unlike = 0, others = 0;
    LootItem_array_d* before[zox_tst_loot_seeds];
    for (uint seed = 0; seed < zox_tst_loot_seeds; seed++) {
        LootItem_array_d* all = before[seed] = loot_roll(world, zox_tst_loot_all, seed);
        LootItem_array_d* one = loot_roll(world, zox_tst_loot_one, seed);
        for (byte i = 0; i < 3; i++) {
            const int count = zox_tst_loot_count(all, zox_tst_loot_items[i]);
            came[i] += count > 0;
            bad += count > zox_tst_loot_quantity;
            quantities[int_min(count, zox_tst_loot_quantity)]++;
            picked[i] += zox_tst_loot_count(one, zox_tst_loot_items[i]);
        }
        not_one += one->size != 1;
        others += seed && !(zox_tst_loot_starts(all, before[0]) && all->size == before[0]->size);
        dispose_LootItem_array_d(one);
    }
    spawn_loot(world, zox_tst_loot_all, zox_tst_loot_items[3], 100, 1);
    for (uint seed = 0; seed < zox_tst_loot_seeds; seed++) {
        LootItem_array_d* after = loot_roll(world, zox_tst_loot_all, seed);
        unlike += !zox_tst_loot_starts(before[seed], after) || after->size != before[seed]->size + 1;
        dispose_LootItem_array_d(after);
        dispose_LootItem_array_d(before[seed]);
    }
    zox_tst_check(!came[0] && came[1] == zox_tst_loot_seeds, "at 0 it came [%i] times, at 100 [%i] of [%i]", came[0], came[1], zox_tst_loot_seeds);
    zox_tst_check(came[2] > zox_tst_loot_seeds / 4 && came[2] < zox_tst_loot_seeds * 3 / 4, "at 50 it came [%i] times of [%i]", came[2], zox_tst_loot_seeds);
    zox_tst_check(!bad && quantities[1] && quantities[zox_tst_loot_quantity], "[%i] over their quantity, [%i] of 1, [%i] of the most",
        bad, quantities[1], quantities[zox_tst_loot_quantity]);
    zox_tst_check(!not_one, "[%i] times one of many gave none or more", not_one);
    zox_tst_check(!picked[0] && picked[1] > picked[2] && picked[2], "shares of 0, 100 and 50 came [%i] [%i] [%i] times", picked[0], picked[1], picked[2]);
    zox_tst_check(!unlike, "[%i] seeds gave other loot again, one added at the end", unlike);
    zox_tst_check(others, "every seed gave the same loot");
}

// tst: loot_nested, a group in a group gives its loot (loot_roll), and one that is in itself ends
//  - run: bash bsh/tst.sh loot_nested
static entity zox_tst_loot_outer, zox_tst_loot_loop, zox_tst_loot_inner_item;

static byte zox_tst_loot_nested_ready(ecs* world) {
    const entity realm = zox_new();
    zox_tst_loot_inner_item = zox_new();
    const entity inner = spawn_loot_group(world, realm, "fixture inner");
    spawn_loot(world, inner, zox_tst_loot_inner_item, 100, 1);
    zox_tst_loot_outer = spawn_loot_group(world, realm, "fixture outer");
    spawn_loot_of(world, zox_tst_loot_outer, inner, 100);
    zox_tst_loot_loop = spawn_loot_group(world, realm, "fixture loop");
    spawn_loot(world, zox_tst_loot_loop, zox_tst_loot_inner_item, 100, 1);
    spawn_loot_of(world, zox_tst_loot_loop, zox_tst_loot_loop, 100);
    return 1;
}

static void zox_tst_loot_nested_check(ecs* world) {
    LootItem_array_d* loot = loot_roll(world, zox_tst_loot_outer, 666);
    zox_tst_check(loot->size == 1 && loot->data[0].item == zox_tst_loot_inner_item, "the group in it gave [%i] things", (int) loot->size);
    dispose_LootItem_array_d(loot);
    loot = loot_roll(world, zox_tst_loot_loop, 666);     // its one error is logged
    zox_tst_check(loot->size == loot_depth_max, "a group in itself gave [%i] things, not [%i]", (int) loot->size, loot_depth_max);
    dispose_LootItem_array_d(loot);
}
