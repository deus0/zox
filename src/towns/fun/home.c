// Homes: one place for a home: its ground levelled with steps to its door (town_map_system), its blocks as boxes
//  (build_home, filled into chunks by town_walls_system)
//  - its ground: HomeFloor is the terrain at its middle - 1; its floor block is +1 and the door starts at +2. The
//    heightmap under it and a block round it include that floor block, with steps from its door to the natural ground
//  - it faces its door to its town's middle (HomeFacing), written in its own frame (fun/build.c): x across, z out of
//    its front
//  - its type (HomeStyle, home_types): its levels, its roof and its walls' blocks, from its seed (spawn_home)
//  - its roof: flat, or peaked (rising a block a column in from its long sides to a ridge, gable walls at its ends),
//    in its biome's wood, a glow stone set into its middle (lights inside, shows outside)
//  - a door in its doorway (a block wide, two tall), a bed in its back corner, a second in the other for a wide home,
//    a table at each bed's head with a lamp on it (pieces, fun/build.c: written with their block data like a placed
//    one, items/fun/multi_block.c)
//  - its levels: one, or two (HomeHeight home_level_height * 2 + 2, deep homes only): an upper floor, stairs up along
//    its right wall from its front to a hole in that floor, a table and lamp in its back left corner
//  - 0 to 3 blocks that smash (home_smash_max: crates, barrels, pots) along its side walls
//  - a sign with its name (ZoxName) hung outside by its door, at eye height
//  - windows at eye height on each level, in its left and back walls (their middles)
#define town_homes_max 64
#define home_door_width 2   // its steps and road, its doorway is a block wide
#define home_two_beds 4     // its half width (across) from which it has two beds
#define home_steps 6        // columns in front of its door stepping to the ground
#define home_level_height 4 // a level's floor to the next one's
#define home_hall_height 7  // a hall's walls
#define home_stairs 4       // stairs to its upper floor, the last level with it

static inline byte home_floor_level(int ground) {
    return int_clamp(ground - 1, 0, 255);
}

typedef struct {
    int2 center;
    byte2 half;     // its size / 2 in the world (x, z), its walls at center +- half
    byte style;     // its type, home_types
    byte floor;
    byte facing;
    byte height;    // its walls, its roof on top
    const char* name;   // its ZoxName, on its sign, NULL for none
    uint seed;      // its Seed: its smashable blocks
    byte portal;    // it's a portal house, not a home (fun/portal_house.c)
} TownHome;

typedef struct {
    ushort wall;
    ushort floor;
    ushort roof;      // its biome's wood
    ushort glow;      // a glow stone in the roof, 0 for none
    ushort door;      // its door, beds and their fillers (BlockDoor, BlockBed, BlockFiller), 0 for none
    ushort bed;
    ushort filler;
    ushort door_filler;   // its door's, it stops light while it's shut (block_filler_voxel)
    ushort table;         // beside its beds, a table lamp on it (BlockTable, BlockTableLamp), 0 for none
    ushort table_lamp;
    ushort pot_plant;     // on 1 in 5 homes' bedside tables, not a table lamp (BlockPotPlant), 0 for none
    ushort stairs;        // to its upper floor (BlockStairs)
    ushort window;        // in its walls (BlockWindow), 0 for none
    ushort sign;          // by its door, its name on it (BlockSignMounted), 0 for none
    const ushort* smash; // blocks that smash (BlockSmash), smash_count kinds, up to smash_max of them in a home
    ushort smash_count;
    byte smash_max;
    ushort stone;         // a hall's walls (its biome's, BlockStone), and what's in and by one: BlockBookshelf, BlockTorch,
    ushort shelf;         //  BlockFlowerBox, 0 for none
    ushort torch;
    ushort flowers;
    ushort shop_window, awning, awning_edge, shop_sign, lantern;  // a shop's front (fun/shop.c), BlockShopWindow and so on
    ushort stand, display, counter, till, stool, crate, barrel;   //  and inside
} HomeBlocks;

// its stairwell's light (two levels): a window in the wall by its stairs, or a lamp at their top
#define home_stair_window 1
#define home_stair_lamp 2

// a kind of home: its levels, its roof, its walls in its biome's wood or bricks, its stairwell's light
typedef struct {
    const char* name;
    byte levels;
    byte peaked;        // blocks its roof rises a column in, 0 flat
    byte wooden;
    byte stair_light;
    byte eaves;         // columns its roof hangs out over its walls
    byte raised;        // blocks its floor stands over the ground, on a plinth, steps up to its door
    byte hall;          // one long room in a timber frame, its walls stone (build_home_hall)
    byte cellar;        // a level under its ground
} HomeType;

// one level types first: deep homes (a half depth of home_deep or more) pick any of the first home_types_any, the rest only
//  those; the elder's and a shop are no home's (ins/elder_house.c, shop.c)
#define home_types_count 7
#define home_types_any 5
#define home_types_one_level 3
#define home_type_elder 5
#define home_type_shop 6
#define home_deep 4
static const HomeType home_types[home_types_count] = {
    { "hut", 1, 0, 0, 0 },
    { "cottage", 1, 1, 0, 0 },
    { "cabin", 1, 1, 1, 0 },
    { "house", 2, 1, 0, home_stair_window },
    { "tower", 2, 0, 1, home_stair_lamp },
    { "elder", 1, 2, 0, 0, 1, 2, 1 },
    { "shop", 2, 1, 0, 0, 1, 0, 0, 1 },
};

static inline const HomeType* home_type(byte style) {
    return &home_types[style < home_types_count ? style : 0];
}

// its type (HomeStyle) from its seed, those its depth fits
static inline byte home_type_for(lint seed, byte2 size, byte facing) {
    const int depth = (facing & 1 ? size.x : size.y) / 2;
    return (byte) ((seed / 7) % (depth >= home_deep ? home_types_any : home_types_one_level));
}

// its walls' height (HomeHeight): a level's, or two
static inline byte home_height_of(byte style) {
    const HomeType* type = home_type(style);
    return type->levels > 1 ? home_level_height * 2 + 2 : type->hall ? home_hall_height : 6;
}

// its levels, from its height: two for a two level home's, else one
static inline byte home_levels(const TownHome* h) {
    return h->height >= home_level_height * 2 + 2 ? 2 : 1;
}

static inline TownHome town_home(ecs* world, entity home) {
    const byte2 size = zox_getv(home, HomeSize);
    return (TownHome) { zox_getv(home, BlockPosition2), { size.x / 2, size.y / 2 }, zox_getv(home, HomeStyle),
        zox_getv(home, HomeFloor), zox_getv(home, HomeFacing), zox_getv(home, HomeHeight),
        zox_has(home, ZoxName) ? zox_get(home, ZoxName)->value : NULL, (uint) zox_getv(home, Seed), zox_has(home, PortalHouse) };
}

// a town's buildings, its homes, its elder's house, its shop, then its portal house: how many
static inline byte town_buildings(ecs* world, entity town, TownHome* homes, byte most) {
    const entity kinds[] = { zox_id(Home), zox_id(ElderHouse), zox_id(ShopHouse), zox_id(PortalHouse) };
    byte count = 0;
    for (byte k = 0; k < sizeof(kinds) / sizeof(*kinds); k++) {
        zox_each_child(world, town, kinds[k], home) {
            if (count < most) {
                homes[count++] = town_home(world, home);
            }
        }
    }
    return count;
}

// its half size in its own frame (x across, z out of its front)
static inline int2 home_half_local(const TownHome* h) {
    return h->facing & 1 ? (int2) { h->half.y, h->half.x } : (int2) { h->half.x, h->half.y };
}

// the column in front of a home's door, a step out on its steps
static inline int2 home_door_front(ecs* world, entity home) {
    const TownHome h = town_home(world, home);
    return int2_add(h.center, build_turn(h.facing, 0, home_half_local(&h).y + 2));
}

// how many sleep in it: a bed in a back corner, a second in the other for a wide home, one in a hall and over a shop
static inline byte home_beds(const TownHome* h) {
    const HomeType* type = home_type(h->style);
    return h->portal ? 0 : home_half_local(h).x >= home_two_beds && !type->hall && !type->cellar ? 2 : 1;
}

// beside a bed, at its foot, its table at its head: the back left one its first, a shop's upstairs at its front
static inline int3 home_bed_stand_at(const TownHome* h, byte bed) {
    const byte upstairs = home_type(h->style)->cellar;
    const int2 half = home_half_local(h);
    const int2 at = int2_add(h->center, build_turn(h->facing, (half.x - 2) * (bed ? 1 : -1), (half.y - 2) * (upstairs ? 1 : -1)));
    return (int3) { at.x, h->floor + 2 + upstairs * home_level_height, at.y };
}

static inline int3 home_bed_stand_block(const TownHome* h) {
    return home_bed_stand_at(h, 0);
}

// if a block is inside its walls, on any of its floors
static inline byte home_holds(const TownHome* h, int3 at) {
    return abs(at.x - h->center.x) < h->half.x && abs(at.z - h->center.y) < h->half.y &&
        at.y > h->floor + 1 - home_type(h->style)->cellar * home_level_height && at.y <= h->floor + h->height;
}

static inline float3 home_bed_respawn(ecs* world, entity home, float scale, float half_height) {
    const TownHome h = town_home(world, home);
    const int3 at = home_bed_stand_block(&h);
    return (float3) { (at.x + 0.5f) * scale, at.y * scale + half_height, (at.z + 0.5f) * scale };
}

// a player's home in a town, by their index: its homes in order, round again past the last (shared: how many had it
//  before them), 0 if it has none
static inline entity town_home_for(ecs* world, entity town, byte player_index, byte* shared) {
    entity homes[zox_children_capacity];
    const uint count = zox_get_children_by_id(world, town, homes, zox_children_capacity, zox_id(Home));
    *shared = count ? player_index / count : 0;
    return count ? homes[player_index % count] : 0;
}

// the homes of a chunk's region whose columns, or what's out of them (a sign, eaves, steps), cross the chunk (x from, to
//  inclusive, z too)
static inline byte town_homes_in(ecs* world, entity region, int2 from, int2 to, TownHome* homes) {
    byte count = 0;
    if (!zox_valid(region)) {
        return 0;
    }
    zox_each_child(world, region, zox_id(Town), town) {
        TownHome buildings[town_homes_max];
        const byte buildings_count = town_buildings(world, town, buildings, town_homes_max);
        for (byte h = 0; h < buildings_count && count < town_homes_max; h++) {
            const TownHome home = buildings[h];
            const byte out = home_type(home.style)->raised ? home_steps : 2;
            if (home.center.x + home.half.x + out < from.x || home.center.x - home.half.x - out > to.x ||
                home.center.y + home.half.y + out < from.y || home.center.y - home.half.y - out > to.y) {
                continue;
            }
            homes[count++] = home;
        }
    }
    return count;
}

// its ground in a column: its floor under it and a block round it, steps in front of its door, -1 if it leaves it
//  - natural: the terrain's height there
static inline int home_ground_at(const TownHome* h, int2 g, int natural) {
    const int2 local = build_unturn(h->facing, int2_sub(g, h->center));
    const int2 half = home_half_local(h);
    const int floor = h->floor + 1;
    if (abs(local.x) <= half.x + 1 && abs(local.y) <= half.y + 1) {
        return floor;
    }
    const int out = local.y - half.y;
    if (abs(local.x) > home_door_width / 2 || out < 1 || out > home_steps) {
        return -1;
    }
    // a block a column towards the ground, from the margin (at its floor) outside its door
    const int step = out - 1;
    if (natural < floor - step) {
        return floor - step;
    }
    if (natural > floor + step) {
        return floor + step;
    }
    return natural;
}

// a single block piece (a table, its lamp, stairs, a window) at a point in its frame, its front (+z) to a way
static inline void build_single(Building* b, int3 at, int2 way, ushort block, ushort filler) {
    build_multi(b, at, int3_one, (int3) { 0, 0, 1 }, way, block, filler);
}

// its furniture: a bed along a wall, its pillow at a side wall, a table beside its head with a lamp on it; a second bed in
//  the other corner for a wide home
//  - at: the second bed's pillow, the first's across from it; in: the way from its wall into the room, along z
static inline void build_home_beds(Building* b, int3 at, int in, byte beds, const HomeBlocks* blocks, ushort lamp) {
    for (int side = -1; side < beds; side += 2) {
        build_multi(b, (int3) { side * at.x, at.y, at.z }, (int3) { 2, 1, 1 }, (int3) { 1, 0, 0 }, (int2) { -side, 0 },
            blocks->bed, blocks->filler);
        build_single(b, (int3) { side * at.x, at.y, at.z + in }, (int2) { 0, 1 }, blocks->table, blocks->filler);
        build_single(b, (int3) { side * at.x, at.y + 1, at.z + in }, (int2) { 0, 1 }, lamp, blocks->filler);
    }
}

// its upper floor over its first level, a hole over its stairs: up its right wall from its front, the last step in
//  that floor, a table with a lamp in its back left corner; its stairwell lit (a window beside its stairs, or a lamp
//  on the floor at their top)
static inline void build_home_upper(Building* b, int x, int z, byte stair_light, const HomeBlocks* blocks) {
    const int y = 1 + home_level_height;
    if (stair_light == home_stair_window) {
        build_single(b, (int3) { x, 4, z - 2 }, (int2) { 1, 0 }, blocks->window, blocks->filler);
    } else if (stair_light == home_stair_lamp) {
        build_single(b, (int3) { x - 2, y + 1, z - 1 }, (int2) { 0, 1 }, blocks->table_lamp, blocks->filler);
    }
    build_single(b, (int3) { -x + 1, y + 1, -z + 1 }, (int2) { 0, 1 }, blocks->table, blocks->filler);
    build_single(b, (int3) { -x + 1, y + 2, -z + 1 }, (int2) { 0, 1 }, blocks->table_lamp, blocks->filler);
    build_box(b, (int3) { -x + 1, y, -z + 1 }, (int3) { x - 1, y, z - 1 }, blocks->floor);
    build_box(b, (int3) { x - 1, y, z - home_stairs + 1 }, (int3) { x - 1, y, z - 1 }, 0);
    for (int i = 0; i < home_stairs; i++) {
        build_single(b, (int3) { x - 1, 2 + i, z - 1 - i }, (int2) { 0, 1 }, blocks->stairs, blocks->filler);
    }
}

// a window in its left and back walls' middles at eye height (its second block up) on each level, facing out
static inline void build_home_windows(Building* b, int x, int z, byte levels, const HomeBlocks* blocks) {
    for (byte l = 0; l < levels; l++) {
        const int y = 3 + l * home_level_height;
        build_single(b, (int3) { -x, y, 0 }, (int2) { -1, 0 }, blocks->window, blocks->filler);
        build_single(b, (int3) { 0, y, -z }, (int2) { 0, -1 }, blocks->window, blocks->filler);
    }
}

// its sign, hung outside at eye height x along its front, facing out: its name on it
static inline void build_home_sign(Building* b, int x, int z, const char* name, const HomeBlocks* blocks) {
    const byte before = b->pieces_count;
    if (name && name[0]) {
        build_single(b, (int3) { x, 3, z + 1 }, (int2) { 0, 1 }, blocks->sign, blocks->filler);
    }
    if (b->pieces_count > before) {
        b->pieces[before].words = name;
    }
}

// 0 to smash_max smashable blocks, picked by its seed, on its floor along its side walls: past its beds' tables, clear of
//  its middle column (from its door in), and of its stairs' side
static inline void build_home_smash(Building* b, const TownHome* h, int x, int z, const HomeBlocks* blocks) {
    if (!blocks->smash_count || !blocks->smash_max) {
        return;
    }
    uint state = seed_stream(h->seed, 0x534D);
    const int deep = 2 * z - 3, sides = home_levels(h) > 1 ? 1 : 2;     // spots along a wall
    int left = seed_next(&state) % (blocks->smash_max + 1);
    for (int spots = deep * sides, i = 0; i < deep * sides && left; i++, spots--) {
        // each spot as likely as the rest: as many as are left of those to look at
        if ((int) (seed_next(&state) % spots) >= left) {
            continue;
        }
        left--;
        const byte way = seed_next(&state) % 4;
        build_single(b, (int3) { (i / deep ? 1 : -1) * (x - 1), 2, -z + 3 + i % deep }, build_turn(way, 0, 1),
            blocks->smash[seed_next(&state) % blocks->smash_count], blocks->filler);
    }
}

// a raised home's plinth, a block out round its walls, and its steps from its door down to the ground (home_ground_at's): as
//  deep as the ground can be under them, only what's over it shows
static inline void build_home_plinth(Building* b, int x, int z, ushort block) {
    const int deep = 1 - home_steps;
    build_box(b, (int3) { -x - 1, 2, -z - 1 }, (int3) { x + 1, 3, z + 1 }, 0);     // no grass on it
    build_box(b, (int3) { -x - 1, deep, -z - 1 }, (int3) { x + 1, 1, z + 1 }, block);
    for (int i = 1; i < home_steps; i++) {
        build_box(b, (int3) { -home_door_width / 2, deep, z + 1 + i }, (int3) { home_door_width / 2, 1 - i, z + 1 + i }, block);
    }
}

// a hall's inside and front: a long table down its middle, lamps on it and seats either side (stairs, their backs to the
//  walls), shelves by the bed, windows along its sides and by its door, a torch at each front corner
static inline void build_home_hall(Building* b, int x, int z, const HomeBlocks* blocks) {
    const int long_half = z - 4;    // clear of its bed and its door
    for (int i = -long_half; i <= long_half; i++) {
        build_single(b, (int3) { 0, 2, i }, (int2) { 0, 1 }, blocks->table, blocks->filler);
        if ((i + long_half) % 2) {
            continue;
        }
        build_single(b, (int3) { 0, 3, i }, (int2) { 0, 1 }, blocks->table_lamp, blocks->filler);
        build_single(b, (int3) { -1, 2, i }, (int2) { 1, 0 }, blocks->stairs, blocks->filler);
        build_single(b, (int3) { 1, 2, i }, (int2) { -1, 0 }, blocks->stairs, blocks->filler);
    }
    for (int i = 0; i < 4; i++) {
        build_single(b, (int3) { x - 1 - i / 2, 2 + i % 2, -z + 1 }, (int2) { 0, 1 }, blocks->shelf, blocks->filler);
    }
    for (int side = -1; side <= 1; side += 2) {
        for (int i = -z + 3; i <= z - 2; i += 3) {
            build_single(b, (int3) { side * x, 3, i }, (int2) { side, 0 }, blocks->window, blocks->filler);
        }
        build_single(b, (int3) { side * (x - 1), 3, z }, (int2) { 0, 1 }, blocks->window, blocks->filler);
        build_single(b, (int3) { side * (x - 1), 2, z + 1 }, (int2) { 0, 1 }, blocks->flowers, blocks->filler);
        build_single(b, (int3) { side * (x + 1), 2, z + 1 }, (int2) { 0, 1 }, blocks->torch, blocks->filler);
    }
}

// its timber frame, over its walls and gables: posts at its corners, beams across its ends at its walls' top, and a post up
//  each gable. A beam over its table; glow stones in that and in its front gable, seen over the square at night
static inline void build_home_timber(Building* b, int x, int z, int top, const HomeBlocks* blocks) {
    for (int end = -1; end <= 1; end += 2) {
        for (int side = -1; side <= 1; side += 2) {
            build_box(b, (int3) { side * x, 2, end * z }, (int3) { side * x, top - 1, end * z }, blocks->roof);
        }
        build_box(b, (int3) { -x, top, end * z }, (int3) { x, top, end * z }, blocks->roof);
        build_box(b, (int3) { 0, top, end * z }, (int3) { 0, top + 2 * x - 1, end * z }, blocks->roof);
    }
    build_box(b, (int3) { 1 - x, top - 1, 0 }, (int3) { x - 1, top - 1, 0 }, blocks->roof);
    if (blocks->glow) {
        build_box(b, (int3) { 0, top - 1, 0 }, (int3) { 0, top - 1, 0 }, blocks->glow);
        build_box(b, (int3) { 0, top + 2, z }, (int3) { 0, top + 2, z }, blocks->glow);
    }
    build_single(b, (int3) { -1, top + 2, z }, (int2) { 0, 1 }, blocks->window, blocks->filler);
    build_single(b, (int3) { 1, top + 2, z }, (int2) { 0, 1 }, blocks->window, blocks->filler);
}

// a box of a roof: across its ridge (from, to), up, and along it
static inline void build_across(Building* b, byte along_x, int2 across, int2 up, int2 along, ushort block) {
    build_box(b, along_x ? (int3) { along.x, up.x, across.x } : (int3) { across.x, up.x, along.x },
        along_x ? (int3) { along.y, up.y, across.y } : (int3) { across.y, up.y, along.y }, block);
}

// its roof: flat, or layers rising to a ridge along its longer side, out over its walls by its eaves, gables filling its
//  ends. How far over its walls' top its ridge is
static inline int build_home_roof(Building* b, int x, int z, int top, const HomeType* type, ushort roof, ushort wall) {
    if (!type->peaked) {
        build_box(b, (int3) { -x, top, -z }, (int3) { x, top, z }, roof);
        return 0;
    }
    const byte along_x = x >= z;
    const int half = along_x ? z : x, end = along_x ? x : z, over = end + type->eaves;
    for (int i = -type->eaves; i <= half; i++) {
        const int out = half - i;
        const int2 up = { top + i * type->peaked, top + (i + 1) * type->peaked - 1 };
        build_across(b, along_x, (int2) { -out, -out }, up, (int2) { -over, over }, roof);
        build_across(b, along_x, (int2) { out, out }, up, (int2) { -over, over }, roof);
        for (int side = -1; side <= 1 && i >= 0 && out > 0; side += 2) {
            build_across(b, along_x, (int2) { 1 - out, out - 1 }, up, (int2) { side * end, side * end }, wall);
        }
    }
    return (half + 1) * type->peaked - 1;
}

// its shell: its floor, its walls, its room cleared, its door
static inline void build_home_walls(Building* b, const TownHome* h, ushort wall, const HomeBlocks* blocks) {
    *b = (Building) { .center = h->center, .facing = h->facing, .floor = h->floor };
    const int2 half = home_half_local(h);
    const int x = half.x, z = half.y, top = h->height;
    if (home_type(h->style)->raised) {
        build_home_plinth(b, x, z, blocks->wall);
    }
    // its floor, a block over its ground
    build_box(b, (int3) { -x, 1, -z }, (int3) { x, 1, z }, blocks->floor);
    // clear the room too: ground levelling leaves water over a floor below the sea (tst home_foundations)
    build_box(b, (int3) { -x + 1, 2, -z + 1 }, (int3) { x - 1, top - 1, z - 1 }, 0);
    // its walls
    build_box(b, (int3) { -x, 2, -z }, (int3) { x, top - 1, -z }, wall);
    build_box(b, (int3) { -x, 2, z }, (int3) { x, top - 1, z }, wall);
    build_box(b, (int3) { -x, 2, -z }, (int3) { -x, top - 1, z }, wall);
    build_box(b, (int3) { x, 2, -z }, (int3) { x, top - 1, z }, wall);
    // its doorway, in the middle of its front, a door in it: its face out, it swings in (its model's +z, inwards)
    build_box(b, (int3) { 0, 2, z }, (int3) { 0, 3, z }, 0);
    build_multi(b, (int3) { 0, 2, z }, (int3) { 1, 2, 1 }, (int3) { 0, 0, 1 }, (int2) { 0, -1 }, blocks->door, blocks->door_filler);
}

// a home as boxes: its shell, furniture, roof and glow stone, glow set to its glow stone (world blocks)
static inline void build_home(Building* b, const TownHome* h, const HomeBlocks* blocks, int3* glow) {
    const int2 half = home_half_local(h);
    const int x = half.x, z = half.y, top = h->height;
    const HomeType* type = home_type(h->style);
    const ushort wall = type->hall && blocks->stone ? blocks->stone : type->wooden ? blocks->roof : blocks->wall;
    build_home_walls(b, h, wall, blocks);
    // 1 in 5 homes (by its place) a pot plant on its bedside tables, not a lamp
    const byte potted = blocks->pot_plant && (uint) (h->center.x * 31 + h->center.y * 17) % 5 == 0;
    build_home_beds(b, (int3) { x - 1, 2, -z + 1 }, 1, home_beds(h), blocks, potted ? blocks->pot_plant : blocks->table_lamp);
    if (type->hall) {
        build_home_hall(b, x, z, blocks);
    } else {
        if (home_levels(h) > 1) {
            build_home_upper(b, x, z, type->stair_light, blocks);
        }
        build_home_smash(b, h, x, z, blocks);
        build_home_windows(b, x, z, home_levels(h), blocks);
    }
    build_home_sign(b, 1, z, h->name, blocks);     // beside its door
    const int ridge = top + build_home_roof(b, x, z, top, type, blocks->roof, wall);
    if (type->hall) {
        build_home_timber(b, x, z, top, blocks);
    }
    // its glow stone, set into the middle of its roof (lights the room under it, shows outside)
    *glow = (int3) { h->center.x, h->floor + ridge, h->center.y };
    if (blocks->glow) {
        build_box(b, (int3) { 0, ridge, 0 }, (int3) { 0, ridge, 0 }, blocks->glow);
    }
}
