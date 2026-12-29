// the ground painted by its heat (ai/navi): a see through sheet over each chunk that has one, cold to hot in its realm's
//  theme's colours, nothing where nobody can stand
//  - made again as its chunk's heat is (NaviBuilt), gone with it
#define heat_paint_over 0.06f       // blocks over the ground
#define heat_paint_alpha 0.8f
#define heat_paint_glow 85         // what's hot's is three times it
#define heat_paint_gap 0.05f        // blocks to each side of a place, so they read one by one

typedef struct {
    byte3 at;
    byte heat;
} HeatPlace;

// where one there stands, or swims at the top of its liquid: how many of a chunk's places, up to `most`
static int heat_places(const NaviGround* ground, const NaviOctree* octree, byte depth, HeatPlace* places, int most) {
    const byte no_room = navi_is_solid | navi_is_liquid;
    int count = 0;
    for (int x = 0; x < ground->length; x++) for (int z = 0; z < ground->length; z++) for (int y = 0; y < ground->length; y++) {
        if (*navi_kind(ground, x, y, z) & no_room || !(*navi_kind(ground, x, y - 1, z) & no_room)) {
            continue;
        }
        const byte3 at = { x, y, z };
        const byte heat = getv_NaviOctree(octree, depth, at);
        if (heat != navi_none && heat != navi_unknown && count < most) {
            places[count++] = (HeatPlace) { at, heat };
        }
    }
    return count;
}

typedef struct {
    color cold, warm, hot;
} HeatColors;

static HeatColors heat_colors(ecs* world, entity realm) {
    return (HeatColors) {
        find_coolest_color(world, realm, zox_id(ColorMid), zox_id(ColorVivid), (color) { 40, 90, 220, 255 }),
        find_warmest_color(world, realm, zox_id(ColorMid), zox_id(ColorMuted), (color) { 150, 135, 120, 255 }),
        find_warmest_color(world, realm, zox_id(ColorLight), zox_id(ColorVivid), (color) { 255, 120, 30, 255 })
    };
}

// from cold through warm, a pale one, to what's hot, that glows (a mesh's colour's alpha): roads stand out of what's round them
static color heat_color(HeatColors ends, byte heat) {
    const byte over = heat > navi_warm;
    const color a = over ? ends.warm : ends.cold, b = over ? ends.hot : ends.warm;
    const float t = float_min(1, over ? (heat - navi_warm) / (float) (navi_hot - navi_warm) : (heat - navi_cold) / (float) (navi_warm - navi_cold));
    return (color) { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, heat_paint_glow * (over ? 1 + 2 * t : 1) };
}

static void heat_paint_spawn(ecs* world, entity chunk, entity material, float3 corner, float scale, HeatColors ends, const HeatPlace* places, int count) {
    Sheet sheet = { 0 };
    const float low = heat_paint_gap, high = 1 - heat_paint_gap;
    const float2 corners[] = { { low, low }, { low, high }, { high, high }, { high, low } };
    for (int i = 0; i < count; i++) {
        const byte3 at = places[i].at;
        SheetPatch patch = { .painted = heat_color(ends, places[i].heat) };
        for (byte j = 0; j < 4; j++) {
            patch.corners[j] = float3_scale((float3) { at.x + corners[j].x, at.y + heat_paint_over, at.z + corners[j].y }, scale);
        }
        sheet_add(&sheet, patch);
    }
    const entity e = sheet_spawn(world, chunk, corner, &sheet);
    zox_link(world, e, MaterialLink, material);
    zox_add(e, TransparentMesh);
    zox_add(e, HeatPaint);
}

void heat_paint_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ChunkPosition);
    zox_sys_in(NaviOctree);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ChunkPosition, position);
        zox_sys_i(NaviOctree, octree);
        const entity terrain = zox_get_parent(world, e);
        zox_each_child(world, e, zox_id(HeatPaint), old) {
            zox_delete(old);
        }
        if (!zox_valid(terrain)) {
            continue;
        }
        const entity realm = zox_get_parent(world, terrain);
        const byte depth = zox_getv(terrain, NodeDepth);
        const float scale = zox_getv(terrain, BlockScale);
        const int length = octree_size(depth), wide = length + navi_side * 2, tall = length + navi_under + 1;
        byte kinds[wide * wide * tall];
        const NaviGround ground = { length, wide, tall, kinds };
        navi_ground_read(world, terrain, realm, position->value, &ground);
        HeatPlace places[length * length * length / 2];
        const int count = heat_places(&ground, octree, depth, places, length * length * length / 2);
        if (count) {
            heat_paint_spawn(world, e, zox_get_link(world, it->system, MaterialLink), float3_scale(int3_to_float3(int3_scale(position->value, length)), scale), scale, heat_colors(world, realm), places, count);
        }
    }
    zox_sys_on_end();
} zoxd_system(heat_paint_system);

// one whose chunk has no heat any more
void heat_paint_gone_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity chunk = zox_get_parent(world, e);
        if (!zox_valid(chunk) || !zox_has(chunk, NaviOctree)) {
            zox_delete(e);
        }
    }
    zox_sys_on_end();
} zoxd_system(heat_paint_gone_system);
