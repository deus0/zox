// tst: elder_house, every town has its elder's house by its square (elder_house_place, towns/sys/homes.c; build_home, fun/home.c)
//  - bare: the walls of towns of every size and thickness, 40 seeds each: there's room for one, a door facing the square
//  - built the largest and the smallest, each way: up its steps a block at a time, in at its door, round its table to its bed,
//    its name on its one sign
//  - a town's building, but no home to give a player
//  - run: bash bsh/tst.sh elder_house
static byte zox_tst_elder_house_ready(ecs* world) {
    (void) world;
    return 1;
}

// from inside its door over its floor to beside its bed, two blocks of air all the way
static byte zox_tst_eh_reaches(const Building* b, const TownHome* h, int x, int z) {
    byte seen[32][32] = { { 0 } };
    int2 queue[1024];
    int head = 0, count = 0;
    queue[count++] = (int2) { 0, z - 1 };
    seen[x][2 * z - 1] = 1;
    while (head < count) {
        const int2 c = queue[head++];
        if (c.x == -x + 2 && c.y == -z + 2) {
            return 1;
        }
        for (byte k = 0; k < 4; k++) {
            const int2 n = int2_add(c, build_turn(k, 0, 1));
            if (abs(n.x) < x && abs(n.y) < z && !seen[n.x + x][n.y + z] &&
                zox_tst_hf_local(b, h, n.x, 2, n.y) <= 0 && zox_tst_hf_local(b, h, n.x, 3, n.y) <= 0) {
                seen[n.x + x][n.y + z] = 1;
                queue[count++] = n;
            }
        }
    }
    return 0;
}

static void zox_tst_elder_house_check(ecs* world) {
    int towns = 0, none = 0, turned = 0, least = 255;
    for (int size = 64; size <= 160; size += 8) for (byte thick = 5; thick < 12; thick++) for (lint seed = 1; seed <= 40; seed++) {
        const byte2 town_size = { size, size > 64 && seed & 1 ? size - 8 : size };
        byte gate_side;
        int gate_along;
        town_gate_place(seed * 977, town_size, thick, &gate_side, &gate_along);
        const TownShape shape = town_shape(seed * 977, int2_zero, town_size, thick, gate_side, gate_along);
        int2 at;
        byte2 s;
        byte facing;
        towns++;
        if (!elder_house_place(&shape, &at, &s, &facing)) {
            none++;
            continue;
        }
        least = int_min(least, int_max(s.x, s.y));
        turned += home_facing_to(at, int2_zero) != facing;
    }
    zox_log("[tst] [metric] elder_house towns [%i] without one [%i], the smallest [%i] deep", towns, none, least);
    zox_tst_check(!none, "[%i] of [%i] towns have no room for their elder's house", none, towns);
    zox_tst_check(!turned, "[%i] elders' houses don't face their square", turned);

    const HomeBlocks blocks = { .wall = zox_tst_hf_wall, .floor = zox_tst_hf_floor, .roof = 3, .bed = zox_tst_hf_bed,
        .filler = zox_tst_hf_filler, .door = 10, .door_filler = 11, .table = zox_tst_hf_table, .table_lamp = zox_tst_hf_lamp,
        .stairs = zox_tst_hf_stairs, .window = zox_tst_hf_window, .sign = zox_tst_hs_sign, .stone = 13, .shelf = 14, .torch = 15,
        .flowers = 16 };
    const entity town = zox_new();
    zox_add(town, Town);
    int steps_wrong = 0, shut = 0, signs_wrong = 0;
    for (byte facing = 0; facing < 4; facing++) for (byte big = 0; big < 2; big++) {
        const byte2 half = big ? (byte2) { 4, 6 } : (byte2) { 3, 4 };
        const byte2 size = facing & 1 ? (byte2) { half.y * 2, half.x * 2 } : (byte2) { half.x * 2, half.y * 2 };
        const entity house = spawn_elder_house(world, prefab_elder_house, town, 666, int2_single(100), size, 20, facing);
        const TownHome h = town_home(world, house);
        Building b;
        int3 glow;
        build_home(&b, &h, &blocks, &glow);
        // the ground is 21, its floor block's level without its plinth
        int last = 21;
        for (int out = home_steps; out >= 1; out--) {
            const int2 column = int2_add(h.center, build_turn(facing, 0, half.y + out));
            const int ground = home_ground_at(&h, column, 21), level = ground < 0 ? 21 : ground;
            steps_wrong += level - last > 1 || level < last || zox_tst_hf_at(&b, (int3) { column.x, level + 1, column.y }) > 0;
            last = level;
        }
        steps_wrong += last != h.floor + 1;
        shut += !zox_tst_eh_reaches(&b, &h, half.x, half.y);
        int signs = 0;
        for (int i = 0; i < b.pieces_count; i++) {
            signs += b.pieces[i].words && !strncmp(b.pieces[i].words, "Elder ", 6);
        }
        signs_wrong += signs != 1 || b.pieces_count >= building_pieces_max || b.count >= building_boxes_max;
    }
    zox_tst_check(!steps_wrong, "[%i] steps up to its door aren't a block each", steps_wrong);
    zox_tst_check(!shut, "[%i] of 8 have no way from their door to their bed", shut);
    zox_tst_check(!signs_wrong, "[%i] of 8 don't have one sign with their elder's name", signs_wrong);
    TownHome buildings[town_homes_max];
    byte shared;
    const byte count = town_buildings(world, town, buildings, town_homes_max);
    zox_tst_check(count == 8, "a town builds [%i] of its 8", count);
    zox_tst_check(!town_home_for(world, town, 0, &shared), "a player was given an elder's house");
    zox_delete(town);
}

static void zox_tsts_elder_house(void) {
    zox_tst_add("elder_house", zox_tst_elder_house_ready, zox_tst_elder_house_check, 30);
    zox_tst_set_setup("elder_house", NULL, 1);
    zox_tst_set_manual("elder_house");
}
