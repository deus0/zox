// a home's corners a block inside its town's walls (they curve, fun/town.c), and it's off the gate's road
static byte town_home_fits(const TownShape* shape, int2 at, byte2 size) {
    byte inside = 1;
    for (byte c = 0; c < 4 && inside; c++) {
        inside = town_inside(shape, (int2) { at.x + (c & 1 ? 1 : -1) * (size.x / 2 + 1), at.y + (c & 2 ? 1 : -1) * (size.y / 2 + 1) }, 1);
    }
    return inside && town_gate_road_clear(shape, at, size);
}

#define town_square_gap 4     // blocks from its square to the front of a building on it
#define shop_village_one_in 4   // villages with one
#define shop_square_of 4        // of this many shops, all but one try its square first

static const byte2 elder_house_halves[] = { { 4, 6 }, { 4, 5 }, { 3, 5 }, { 3, 4 }, { 0, 0 } };
static const byte2 shop_halves[] = { { shop_half_wide, 6 }, { shop_half_wide, shop_half_deep_least }, { 0, 0 } };

// where a building stands on a side of its town's square, its door to it, the side across from the gate first (seen as one comes
//  in), as large as there's room for of its halves (across and deep, the largest first), clear of those placed. 0 if there's none
static byte town_square_place(const TownShape* shape, const byte2* halves, const int2* positions, const byte2* sizes, byte placed,
    int2* at, byte2* size, byte* facing)
{
    static const byte sides[] = { 2, 1, 3, 0 };
    for (int i = 0; halves[i / 4].x; i++) {
        const byte2 half = halves[i / 4];
        const byte side = (shape->gate_side + sides[i % 4]) & 3;
        *at = int2_add(shape->center, build_turn(side, 0, town_square_half + town_square_gap + half.y));
        *size = side & 1 ? (byte2) { half.y * 2, half.x * 2 } : (byte2) { half.x * 2, half.y * 2 };
        *facing = (side + 2) & 3;
        byte clear = town_home_fits(shape, *at, *size);
        for (byte k = 0; k < placed && clear; k++) {
            clear = abs(at->x - positions[k].x) * 2 > size->x + sizes[k].x + 2 || abs(at->y - positions[k].y) * 2 > size->y + sizes[k].y + 2;
        }
        if (clear) {
            return 1;
        }
    }
    return 0;
}

static inline byte elder_house_place(const TownShape* shape, int2* at, byte2* size, byte* facing) {
    return town_square_place(shape, elder_house_halves, NULL, NULL, 0, at, size, facing);
}

// whether a town has a shop: every town and city, a village seldom
static byte town_has_shop(ecs* world, entity town, lint seed) {
    return town_settled(world, town) > settled_village || seed_of(seed, "shop", 0) % shop_village_one_in == 0;
}

// TODO: Add Region Position to Town Positions
// NOTE: Spawns X Towns per region
void homes_spawn_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    uint max_attempts = 100;
    byte min_homes_count = 1;
    byte max_homes_count = 12;
    byte2 home_min_size = (byte2) { 5, 5 };
    byte2 home_max_size = (byte2) { 12, 12 };
    byte2 home_padding = byte2_single(4);
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Seed);
    zox_sys_in(BlockPosition2);
    zox_sys_in(TownSize);
    zox_sys_out(GenerateTown);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Seed, seed);
        zox_sys_i(BlockPosition2, position);
        zox_sys_i(TownSize, size);
        zox_sys_o(GenerateTown, generate);
        // Waits a frame for parent to set on mountains; only its homes' step (its roads' step is sys/roads.c's)
        if (generate->value != 1) {
            continue;
        }
        // byte spawn_count = seed_range(seed->value, towns_count.x, towns_count.y);
        /*entity region = zox_get_parent(world, e);
        if (!zox_valid(region)) {
            continue;
        }*/
        /*entity terrain = zox_get_parent(world, region);
        if (!zox_valid(terrain)) {
            continue;
        }*/
        if (dbg_log) {
            zox_log("   - Town Position [%ix%i]", position->value.x, position->value.y);
        };
        // Spawn Homes
        // Have to corner the position for our finder function
        int2 town_size2 = byte2_to_int2(size->value);
        int2 town_position2 = int2_sub(position->value, int2_half(town_size2));
        // from its seed, the same town has the same homes (zox_rand() gave a different count each time)
        byte spawn_count = seed_range(seed->value * 7349, min_homes_count, max_homes_count);
        if (dbg_log) {
            zox_log("[%s] Is Spawning [%i] Homes", zox_get_name(e), spawn_count);
        };
        // each home's floor: the terrain at its middle (its region's terrain)
        const entity region = zox_get_parent(world, e);
        TerrainHeights th;
        if (!terrain_heights_begin(world, zox_valid(region) ? zox_get_parent(world, region) : 0, &th)) {
            zox_loge("[%s] can't place homes, no terrain heights", zox_get_name(e));
            generate->value = 0;
            continue;
        }
        // placed: only placed homes count, a failed try left a gap the next ones checked against
        // its square first, in its middle, homes placed round it (fun/town.c)
        int2 home_positions[spawn_count + 4];
        byte2 home_sizes[spawn_count + 4];
        home_positions[0] = position->value;
        home_sizes[0] = byte2_single(town_square_half * 2 + 1);
        // clear of its walls, room for a road round them (8 left homes in walls up to 12 thick); its walls curve
        //  (fun/town.c), a home is kept if its corners are a block inside them, tried again elsewhere if not
        const byte2 padding = byte2_single(zox_getv(e, WallThickness) + 3);
        const TownShape shape = town_shape_of(world, e);
        byte placed = 1;
        // its elder's next, so it's always there and by the square, the homes round both
        byte facing;
        if (elder_house_place(&shape, &home_positions[placed], &home_sizes[placed], &facing)) {
            const int2 at = home_positions[placed];
            spawn_elder_house(world, prefab_elder_house, e, seed->value, at, home_sizes[placed], home_floor_level(terrain_height_at(&th, at)), facing);
            placed++;
        }
        // its shop: by the square more often than not, else among the homes, there too when the square's full
        if (town_has_shop(world, e, seed->value)) {
            int2* at = &home_positions[placed];
            byte2* shop_size = &home_sizes[placed];
            byte found = seed_of(seed->value, "shop place", 0) % shop_square_of &&
                town_square_place(&shape, shop_halves, home_positions, home_sizes, placed, at, shop_size, &facing);
            for (int k = 0; k < portal_house_tries && !found; k++) {
                found = region_place_rect(seed->value + 4099 + k * 6151, town_position2, town_size2, padding, byte2_single(shop_half_wide * 2),
                    byte2_single(shop_half_wide * 2 + 1), home_padding, home_positions, home_sizes, placed, NULL, NULL, 0, max_attempts) &&
                    town_home_fits(&shape, *at, *shop_size);
                facing = home_facing_to(*at, position->value);
            }
            if (found) {
                spawn_shop(world, prefab_shop, e, position_seed2(seed->value, *at), *at, *shop_size, home_floor_level(terrain_height_at(&th, *at)), facing);
                placed++;
            }
        }
        const byte homes_end = placed + spawn_count;
        for (int k = 0; k < spawn_count * 3 && placed < homes_end; k++) {
            if (!region_place_rect(seed->value + k * 6151, town_position2, town_size2, padding, home_min_size, home_max_size, home_padding, home_positions, home_sizes, placed, NULL, NULL, 0, max_attempts)) {
                continue;
            }
            const int2 home_position = home_positions[placed];
            const byte2 home_size = home_sizes[placed];
            if (!town_home_fits(&shape, home_position, home_size)) {
                continue;
            }
            placed++;
            lint home_seed = position_seed2(seed->value, home_position);
            const byte floor = home_floor_level(terrain_height_at(&th, home_position));
            spawn_home(world, prefab_home, e, home_seed, home_position, home_size, floor, home_facing_to(home_position, position->value));
            if (dbg_log) {
                zox_log("   + Home [%ix%i] Size [%ix%i]", home_position.x, home_position.y, home_size.x, home_size.y);
            }
        }
        // its portal's house last: the homes it had without one are where they were
        for (int k = 0; k < portal_house_tries && zox_has(e, PortalRegion); k++) {
            if (!region_place_rect(seed->value + 7919 + k * 6151, town_position2, town_size2, padding, byte2_single(portal_house_size),
                byte2_single(portal_house_size + 1), home_padding, home_positions, home_sizes, placed, NULL, NULL, 0, max_attempts)) {
                break;
            }
            if (town_home_fits(&shape, home_positions[placed], home_sizes[placed])) {
                const int2 at = home_positions[placed];
                spawn_portal_house(world, prefab_portal_house, e, zox_get_parent(world, region), position_seed2(seed->value, at), at,
                    home_floor_level(terrain_height_at(&th, at)), home_facing_to(at, position->value), zox_getv(e, PortalRegion));
                break;
            }
        }
        // its roads next, once its homes are in (sys/roads.c)
        generate->value = town_generate_roads;
    }
    zox_sys_on_end();
} zoxd_system(homes_spawn_system);
