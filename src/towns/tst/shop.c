// tst: shop, a town's shop can be walked through (build_shop, towns/fun/shop.c) and has room (town_square_place, sys/homes.c)
//  - bare: every size of town and wall, 40 seeds each: a place by the square clear of its elder's house, or none
//  - built deep and shallow, each way: from inside its door one walks behind its counter to its merchant's place, up to
//    their bed and down to its cellar, on its stairs alone (never over the furniture), two blocks of air all the way
//  - its merchant's name on its one sign, nothing past what a building holds, a town's building but no home to give a player
//  - run: bash bsh/tst.sh shop
#define zox_tst_shop_wide 16
#define zox_tst_shop_under 4    // of its blocks up, those under its floor

static byte zox_tst_shop_ready(ecs* world) {
    (void) world;
    return 1;
}

static byte zox_tst_shop_stands(const Building* b, const TownHome* h, int3 at) {
    return zox_tst_hf_local(b, h, at.x, at.y, at.z) <= 0 && zox_tst_hf_local(b, h, at.x, at.y + 1, at.z) <= 0 &&
        zox_tst_hf_local(b, h, at.x, at.y - 1, at.z) > 0;
}

// how many of three places are walked to from inside its door: its merchant's, beside their bed, its cellar's middle
static int zox_tst_shop_reached(const Building* b, const TownHome* h, int2 half) {
    byte seen[zox_tst_shop_wide][zox_tst_shop_wide][zox_tst_shop_wide] = { 0 };
    static int3 queue[zox_tst_shop_wide * zox_tst_shop_wide * zox_tst_shop_wide];
    const int3 wanted[] = { { 0, 2, shop_counter_at(half.y) - 1 }, { 1 - half.x + 2, 2 + home_level_height, half.y - 1 }, { 0, 2 - home_level_height, 0 } };
    int head = 0, count = 0, reached = 0;
    queue[count++] = (int3) { 0, 2, half.y - 1 };
    while (head < count) {
        const int3 c = queue[head++];
        for (byte w = 0; w < 3; w++) {
            reached += int3_equals(c, wanted[w]);
        }
        for (byte k = 0; k < 4; k++) for (int up = -1; up <= 1; up++) {
            const int2 way = build_turn(k, 0, 1);
            const int3 n = { c.x + way.x, c.y + up, c.z + way.y };
            const int3 upper = up > 0 ? n : c;
            if (up && zox_tst_hf_local(b, h, upper.x, upper.y - 1, upper.z) != zox_tst_hf_stairs) {
                continue;
            }
            if (abs(n.x) >= half.x || abs(n.z) >= half.y || !zox_tst_shop_stands(b, h, n) ||
                (up > 0 && zox_tst_hf_local(b, h, c.x, c.y + 2, c.z) > 0) || (up < 0 && zox_tst_hf_local(b, h, n.x, n.y + 2, n.z) > 0)) {
                continue;
            }
            byte* was = &seen[n.x + half.x][n.y + zox_tst_shop_under][n.z + half.y];
            if (!*was) {
                *was = 1;
                queue[count++] = n;
            }
        }
    }
    return reached;
}

static void zox_tst_shop_check(ecs* world) {
    int towns = 0, squares = 0, over = 0;
    for (int size = 64; size <= 160; size += 8) for (byte thick = 5; thick < 12; thick++) for (lint seed = 1; seed <= 40; seed++) {
        const byte2 town_size = { size, size > 64 && seed & 1 ? size - 8 : size };
        byte gate_side, facing;
        int gate_along;
        town_gate_place(seed * 977, town_size, thick, &gate_side, &gate_along);
        const TownShape shape = town_shape(seed * 977, int2_zero, town_size, thick, gate_side, gate_along);
        int2 at[2];
        byte2 s[2];
        towns++;
        if (!elder_house_place(&shape, &at[0], &s[0], &facing) ||
            !town_square_place(&shape, shop_halves, at, s, 1, &at[1], &s[1], &facing)) {
            continue;
        }
        squares++;
        over += abs(at[0].x - at[1].x) * 2 <= s[0].x + s[1].x + 2 && abs(at[0].y - at[1].y) * 2 <= s[0].y + s[1].y + 2;
    }
    zox_log("[tst] [metric] shop towns [%i] with room by the square [%i]", towns, squares);
    zox_tst_check(!over, "[%i] shops stand in their elder's house", over);
    zox_tst_check(squares > 0, "no town has room by its square");

    const HomeBlocks blocks = { .wall = zox_tst_hf_wall, .floor = zox_tst_hf_floor, .roof = 3, .bed = zox_tst_hf_bed,
        .filler = zox_tst_hf_filler, .table = zox_tst_hf_table, .table_lamp = zox_tst_hf_lamp, .stairs = zox_tst_hf_stairs,
        .window = zox_tst_hf_window, .sign = zox_tst_hs_sign, .stone = 13, .shelf = 14, .flowers = 16, .pot_plant = 17,
        .shop_window = 18, .awning = 19, .awning_edge = 20, .shop_sign = 21, .lantern = 22, .stand = 23, .display = 24, .counter = 25,
        .till = 26, .stool = 27, .crate = 28, .barrel = 29 };
    const entity town = zox_new();
    zox_add(town, Town);
    int shut = 0, signs_wrong = 0, most = 0;
    for (byte facing = 0; facing < 4; facing++) for (byte deep = 0; deep < 2; deep++) {
        const byte2 half = { shop_half_wide, shop_half_deep_least + deep };
        const byte2 size = facing & 1 ? (byte2) { half.y * 2, half.x * 2 } : (byte2) { half.x * 2, half.y * 2 };
        const TownHome h = town_home(world, spawn_shop(world, prefab_shop, town, 666, int2_single(100), size, 20, facing));
        Building b;
        int3 glow;
        build_shop(&b, &h, &blocks, &glow);
        const int reached = zox_tst_shop_reached(&b, &h, (int2) { half.x, half.y });
        if (reached != 3) {
            zox_log("[tst] facing [%i] deep [%i] reached [%i] of 3", facing, deep, reached);
        }
        shut += reached != 3;
        int signs = 0;
        for (int i = 0; i < b.pieces_count; i++) {
            signs += b.pieces[i].words && strstr(b.pieces[i].words, "'s Wares");
        }
        most = int_max(most, b.pieces_count);
        signs_wrong += signs != 1;
        zox_tst_check(b.pieces_count < building_pieces_max && b.count < building_boxes_max, "[%i] pieces and [%i] boxes don't fit",
            b.pieces_count, b.count);
    }
    zox_log("[tst] [metric] shop pieces [%i]", most);
    zox_tst_check(!shut, "[%i] of 8 can't be walked through", shut);
    zox_tst_check(!signs_wrong, "[%i] of 8 don't have one sign with their merchant's name", signs_wrong);
    TownHome buildings[town_homes_max];
    byte shared;
    zox_tst_check(town_buildings(world, town, buildings, town_homes_max) == 8, "a town doesn't build its 8");
    zox_tst_check(!town_home_for(world, town, 0, &shared), "a player was given a shop");
    zox_delete(town);
}

static void zox_tsts_shop(void) {
    zox_tst_add("shop", zox_tst_shop_ready, zox_tst_shop_check, 30);
    zox_tst_set_setup("shop", NULL, 1);
    zox_tst_set_manual("shop");
}
