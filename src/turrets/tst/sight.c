// tst: turret_sight, what a placed turret's Target is, in an air chunk (air_chunk.c), its foes bare (Monster, a place)
//  - of two in its range the closest; a wall between, the other; neither once it's a pal's (AllyLink), dead, out of its
//    range or behind its surface
//  - its head turns to its foe (its barrel on it)
//  - run: bash bsh/tst.sh turret_sight
#define zox_tst_tsight_at ((byte3) { 8, 8, 8 })
#define zox_tst_tsight_range 6
#define zox_tst_tsight_cases 7

typedef struct {
    const char* name;
    float3 places[2];   // from the turret, blocks. It's on a floor
    byte wall;          // one 2 blocks along +x, by the first
    byte pal;           // the first is
    byte dead;          // the second is
    byte seen;          // 0 none, else which
} zox_tst_tsight_case;

static const zox_tst_tsight_case zox_tst_tsights[zox_tst_tsight_cases] = {
    { "the closest", { { 3, 0, 0 }, { 0, 0, 5 } }, 0, 0, 0, 1 },
    { "the other, the closest behind a wall", { { 3, 0, 0 }, { 0, 0, 5 } }, 1, 0, 0, 2 },
    { "the closest again", { { 3, 0, 0 }, { 0, 0, 5 } }, 0, 0, 0, 1 },
    { "the other, the closest under its floor", { { 0.5f, -3, 0 }, { 0, 0, 5 } }, 0, 0, 0, 2 },
    { "none, one past its range, one under its floor", { { 0, 6.5f, 0 }, { 1, -3, 0 } }, 0, 0, 0, 0 },
    { "the other, the closest a pal", { { 3, 0, 0 }, { 0, 0, 5 } }, 0, 1, 0, 2 },
    { "none, a pal and a dead one", { { 3, 0, 0 }, { 0, 0, 5 } }, 0, 1, 1, 0 },
};

static void zox_tst_tsight_set(ecs* world, const zox_tst_turret* t, entity chunk) {
    const zox_tst_tsight_case* c = &zox_tst_tsights[t->index];
    const float3 middle = byte3_to_float3(zox_tst_tsight_at);
    for (byte i = 0; i < 2; i++) {
        zox_setv(t->foes[i], Position3D, zox_tst_air_position(world, chunk, float3_add(middle, c->places[i])));
    }
    if (c->pal) {
        zox_link(world, t->foes[0], AllyLink, t->user);
    }
    zox_set_tag(t->foes[1], Dead, c->dead);
    a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = c->wall ? zox_tst_ground_voxel(world, zox_tst_world_realm) : 0,
        .position = { zox_tst_tsight_at.x + 2, zox_tst_tsight_at.y, zox_tst_tsight_at.z } });
}

static void zox_tst_tsight_build(ecs* world, zox_tst_turret* t, entity chunk) {
    t->block = zox_tst_turret_kind(world, zox_tst_world_realm, zox_tst_tsight_range);
    t->user = zox_new();
    ChunkEntities* entities = zox_getm(chunk, ChunkEntities);
    for (byte i = 0; i < 2; i++) {
        t->foes[i] = zox_new();
        zox_add(t->foes[i], Monster);
        add_to_ChunkEntities(entities, t->foes[i]);
    }
    a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = zox_getv(t->block, BlockIndex),
        .position = zox_tst_tsight_at, .data = block_pointing(float3_down) });
    zox_tst_tsight_set(world, t, chunk);
}

static entity zox_tst_tsight_turret(ecs* world, entity chunk) {
    const VoxelNode* node = get_VoxelNode(zox_get(chunk, VoxelNode), zox_getv(chunk, NodeDepth), zox_tst_tsight_at);
    return node && is_linked_VoxelNode(node) ? get_entity_VoxelNode(node) : 0;
}

// its barrel within a degree and a half of its target
static byte zox_tst_tsight_on(ecs* world, entity turret, entity foe) {
    const entity head = zox_tst_turret_head(world, turret);
    if (!zox_valid(head)) {
        return 0;
    }
    const float3 way = float3_normalize(float3_sub(zox_getv(foe, Position3D), zox_getv(turret, Position3D)));
    return float3_dot(float4_rotate_float3(zox_getv(head, Rotation3D), turret_ahead), way) > 0.9997f;
}

static byte zox_tst_turret_sight_ready(ecs* world) {
    zox_tst_step(1.0 / 60);
    const entity chunk = zox_tst_air_chunk(world);
    zox_tst_turret* t = chunk ? zox_tst_turret_state(world, zox_tst_world_realm) : NULL;
    if (!t) {
        return 0;
    }
    if (!t->stage) {
        zox_tst_tsight_build(world, t, chunk);
        t->stage = 1;
        return 0;
    }
    zox_tst_progress(t->index);
    const zox_tst_tsight_case* c = &zox_tst_tsights[t->index];
    zox_tst_waiting = c->name;
    const entity turret = zox_tst_tsight_turret(world, chunk), foe = c->seen ? t->foes[c->seen - 1] : 0;
    if (!zox_valid(turret) || !zox_has(turret, Turret) || zox_getv(turret, Target) != foe ||
        (foe && !zox_tst_tsight_on(world, turret, foe)))
    {
        return 0;
    }
    t->index++;
    if (t->index == zox_tst_tsight_cases) {
        return 1;
    }
    zox_tst_tsight_set(world, t, chunk);
    return 0;
}

static void zox_tst_turret_sight_check(ecs* world) {
    const byte index = zox_get(zox_tst_world_realm, TstTurret)->value.index;
    zox_tst_check(index == zox_tst_tsight_cases, "it never had [%s]", zox_tst_tsights[index % zox_tst_tsight_cases].name);
}
