// tst: senses_who2, who a 2D one sees and hears (sys/notice2.c, sys/sensed2.c): 10 tiles in a cone the way it faces, hearing 8
//  - each to its own row, facing right, one other each: seen ahead, over water, a thing on the ground too. Not past a rock, nor behind
//  - turned round it sees who was behind it
//  - run: bash bsh/tst.sh senses_who2 --module senses
typedef struct {
    const char* name;
    float ahead, pace;
    byte block, thing, seen, heard;
} zox_tst_senses2_case;
enum { zox_tst_senses2_rock = 1, zox_tst_senses2_water };
static const zox_tst_senses2_case zox_tst_senses2_cases[] = {
    { "ahead", .ahead = 5, .seen = 1 },
    { "a thing ahead", .ahead = 5, .thing = 1, .seen = 1 },
    { "past a rock", .ahead = 5, .block = zox_tst_senses2_rock },
    { "walking past a rock", .ahead = 5, .pace = 1, .block = zox_tst_senses2_rock, .heard = 1 },
    { "over water", .ahead = 5, .block = zox_tst_senses2_water, .seen = 1 },
    { "walking behind", .ahead = -5, .pace = 1, .heard = 1 },
    { "right behind", .ahead = -1.5f, .seen = 1 },
    { "too far", .ahead = 11 },
    { "behind", .ahead = -5 },
};
#define zox_tst_senses2_count ((int) (sizeof(zox_tst_senses2_cases) / sizeof(*zox_tst_senses2_cases)))
#define zox_tst_senses2_apart 3     // tiles from a row to the next

static byte zox_tst_senses2_tile(lint seed, int2 tile) {
    (void) seed;
    const int row = tile.y / zox_tst_senses2_apart;
    return tile.x == 2 && tile.y >= 0 && row < zox_tst_senses2_count ? zox_tst_senses2_cases[row].block : 0;
}

static void zox_tst_senses2_run(ecs* world) {
    zox_run(world, zox_id(sense_notice2_system));
    zox_run(world, zox_id(sensed2_system));
}

static void zox_tst_senses_who2_check(ecs* world) {
    const float tile = 0.5f;
    const entity realm = zox_new();
    spawn_block2(world, realm, zox_tst_senses2_rock, 1, "rock", color_white, 0);
    const entity water = spawn_block2(world, realm, zox_tst_senses2_water, 2, "water", color_white, 0);
    zox_setv(water, BlockMaterial, zox_block_material_liquid);
    const entity terrain = spawn_chunk2_parent(world, realm);
    zox_setv(terrain, Scale1, tile);
    spawn_chunks2(world, terrain, int2_single(-1), int2_single(1), 0, zox_tst_senses2_tile);
    entity by[zox_tst_senses2_count], of[zox_tst_senses2_count];
    for (int i = 0; i < zox_tst_senses2_count; i++) {
        const zox_tst_senses2_case c = zox_tst_senses2_cases[i];
        const float y = (i * zox_tst_senses2_apart + 0.5f) * tile;
        by[i] = zox_new();
        zox_setv(by[i], Position2, ((float2) { 0.5f * tile, y }));
        zox_setv(by[i], Rotation2, 0);
        zox_set_link(world, by[i], TerrainLink, terrain);
        senses_add(world, by[i], 10, 0.5f, 8);
        of[i] = zox_ins(world, prefab_character2);
        if (c.thing) {
            zox_delete(of[i]);
            of[i] = zox_new();
            zox_add(of[i], Sensable);
        }
        zox_setv(of[i], Position2, ((float2) { (0.5f + c.ahead) * tile, y }));
        zox_setv(of[i], Velocity2D, ((float2) { c.pace * walk_tiles2 * tile, 0 }));
    }
    zox_tst_senses2_run(world);
    for (int i = 0; i < zox_tst_senses2_count; i++) {
        const zox_tst_senses2_case c = zox_tst_senses2_cases[i];
        const entity e = zox_tst_sensed_of(world, by[i], of[i]);
        const byte seen = e && zox_has(e, Seen), heard = e && zox_has(e, Heard);
        zox_tst_check(seen == c.seen && heard == c.heard, "%s: seen [%i] heard [%i]", c.name, seen, heard);
        zox_setv(by[i], ClockTime, sense_hold + 1000000);
        zox_setv(by[i], Rotation2, 180 * degrees_to_radians);
    }
    zox_tst_senses2_run(world);
    const entity behind = zox_tst_sensed_of(world, by[zox_tst_senses2_count - 1], of[zox_tst_senses2_count - 1]);
    zox_tst_check(behind && zox_has(behind, Seen), "turned round, who was behind isn't seen");
    for (int i = 0; i < zox_tst_senses2_count; i++) {
        zox_delete(by[i]);
        zox_delete(of[i]);
    }
    zox_delete(realm);
}
