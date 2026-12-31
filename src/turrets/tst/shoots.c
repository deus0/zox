// tst: turret_shoots, a placed turret kills a monster in its sight, in an air chunk (air_chunk.c), the monster bare
//  (combat_fixture.c) with a soul, no player anywhere
//  - its shots leave from its barrel's end along it and at the monster, a way that's still in its own block there;
//    its head kicked up by each; its own block isn't hit
//  - they're drawn as its skill's model, their front along their way
//  - the monster dies of them, and the turret has the xp for it, by its level
//  - run: bash bsh/tst.sh turret_shoots
#define zox_tst_tshoots_at ((byte3) { 8, 8, 8 })
#define zox_tst_tshoots_range 6
#define zox_tst_tshoots_health 2.0f     // three shots, an npc's hit 0.7 of its damage
#define zox_tst_tshoots_level 5
#define zox_tst_tshoots_dt (1.0 / 240)  // a fast frame: a shot's still in its own block the next

static entity zox_tst_tshoots_soul(ecs* world, entity e) {
    return zox_tst_turret_under(world, e, zox_id(StatSoul));
}

// its base as solid as can be: the fixture's is a few stalks, a shot from within goes between
static void zox_tst_tshoots_solid(ecs* world, entity model) {
    const byte depth = zox_getv(model, NodeDepth);
    const int length = octree_size(depth);
    VoxelNode* voxels = zox_getm(model, VoxelNode);
    for (int i = 0; i < length * length * length; i++) {
        set_VoxelNode(voxels, depth, (byte3) { i % length, i / length % length, i / length / length }, 1);
    }
    zox_add(model, VoxelNodeDirty);
}

static void zox_tst_tshoots_build(ecs* world, zox_tst_turret* t, entity chunk) {
    t->block = zox_tst_turret_kind(world, zox_tst_world_realm, zox_tst_tshoots_range);
    zox_tst_tshoots_solid(world, zox_get_link(world, t->block, ModelLink));
    zox_link(world, zox_get_link(world, t->block, TurretSkillLink), ModelLink, zox_get_link(world, t->block, ModelLink));
    const float3 at = zox_tst_air_position(world, chunk, float3_add(byte3_to_float3(zox_tst_tshoots_at), (float3) { 3, 0, 3 }));
    const entity foe = zox_tst_combat_character(world, at, zox_tst_tshoots_health);
    zox_add(foe, Monster);
    const entity soul = spawn_stat_level(world, foe, prefab_stat_level, zox_tst_tshoots_level);
    zox_add(soul, StatSoul);
    add_to_ChunkEntities(zox_getm(chunk, ChunkEntities), foe);
    t->foes[0] = foe;
    a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = zox_getv(t->block, BlockIndex),
        .position = zox_tst_tshoots_at, .data = block_pointing(float3_down) });
}

// its first shot, the frame it's there
static void zox_tst_tshoots_first(ecs* world, zox_tst_turret* t, entity turret) {
    zox_each_begin(Projectile);
        for (int i = 0; i < each_it.count; i++) {
            const entity shot = each_it.entities[i];
            if (t->index || zox_get_link(world, shot, ProjectileUser) != turret) {
                continue;
            }
            // it has flown a frame: back to where it began
            const float3 velocity = zox_getv(shot, Velocity3D), way = float3_normalize(velocity);
            const float3 middle = zox_getv(turret, Position3D);
            const float3 from = float3_sub(float3_sub(zox_getv(shot, Position3D), float3_scale(velocity, (float) zox_tst_tshoots_dt)), middle);
            const float half = 0.5f * zox_getv(zox_tst_world_terrain, BlockScale), along = float3_dot(from, way);
            const float aside = float3_distance(from, float3_scale(way, along));
            zox_tst_check(fabsf(along - half) < 0.02f && aside < 0.02f, "its shot began [%.2f] along its barrel and [%.2f] aside, not at its end [%.2f]",
                along, aside, half);
            const float at = float3_dot(way, float3_normalize(float3_sub(zox_getv(t->foes[0], Position3D), middle)));
            zox_tst_check(at > 0.998f, "its first shot went [%.1f] degrees off its foe", acosf(at) * 180 / (float) M_PI);
            zox_tst_check(zox_get_link(world, shot, ModelLink) == zox_get_link(world, t->block, ModelLink) && zox_getv(shot, RenderDepth) &&
                !zox_getv(shot, MeshFade), "its shot isn't drawn as its model");
            const float ahead = float3_dot(way, float4_rotate_float3(zox_getv(shot, Rotation3D), (float3) { 0, 0, -1 }));
            zox_tst_check(ahead > 0.999f, "its shot's front is [%.1f] degrees off its way", acosf(ahead) * 180 / (float) M_PI);
            t->index = 1;
        }
    zox_each_end();
}

static byte zox_tst_turret_shoots_ready(ecs* world) {
    zox_tst_step(zox_tst_tshoots_dt);
    if (!zox_valid(main_app) || !zox_has(main_app, ShadersReady)) {
        return 0;       // a shot is a cube, it has a shader
    }
    const entity chunk = zox_tst_air_chunk(world);
    zox_tst_turret* t = chunk ? zox_tst_turret_state(world, zox_tst_world_realm) : NULL;
    if (!t) {
        return 0;
    }
    if (!t->stage) {
        zox_tst_tshoots_build(world, t, chunk);
        t->stage = 1;
        return 0;
    }
    const entity turret = zox_tst_turret_vode(world, chunk, zox_tst_tshoots_at);
    if (!zox_valid(turret) || !zox_has(turret, Turret)) {
        zox_tst_waiting = "the turret";
        return 0;
    }
    t->user = turret;
    zox_tst_tshoots_first(world, t, turret);
    t->highest = fmaxf(t->highest, zox_getv(zox_tst_turret_head(world, turret), Omega3D).x);
    zox_tst_waiting = "its foe dead, and its xp";
    return zox_has(t->foes[0], Dead) && zox_getv(zox_tst_tshoots_soul(world, turret), ExperienceValue) > 0;
}

static void zox_tst_turret_shoots_check(ecs* world) {
    const zox_tst_turret* t = &zox_get(zox_tst_world_realm, TstTurret)->value;
    zox_tst_check(t->index, "it had no shot");
    zox_tst_check(zox_has(t->foes[0], Dead), "its foe has [%.1f] health left", zox_tst_combat_health(world, t->foes[0]));
    zox_tst_check(zox_valid(t->user) && zox_getv(t->user, StatValue) == turret_health(world, t->block, 1), "its own block was hit");
    const entity soul = zox_tst_tshoots_soul(world, t->user);
    const float xp = zox_valid(soul) ? zox_getv(soul, ExperienceValue) : 0;
    zox_tst_check(xp >= zox_tst_tshoots_level * experience_per_level_min && xp <= zox_tst_tshoots_level * experience_per_level_max,
        "it has [%.2f] xp for a level [%i]", xp, zox_tst_tshoots_level);
    zox_tst_check(t->highest > 0.5f * turret_kick, "its head was kicked up at [%.2f], not [%.2f]", t->highest, turret_kick);
}
