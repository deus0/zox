// tst: player_spawn_gate, the real character-spawn system waits for terrain, then spawns on one fixture ground chunk
static entity zox_tst_psg_terrain;
static entity zox_tst_psg_chunk;
static float zox_tst_psg_scale = 0.5f;     // a block's size, a test of a step bigger than the body climbs by itself sets it

static void zox_tst_player_spawn_gate_ground(ecs* world, entity realm) {
    const entity earth = zox_tst_blocks_add(world, realm, zox_block_material_solid, (color) { 120, 80, 48, 255 });
    const entity tilemap = zox_tst_blocks_tilemap(world, realm);
    const entity terrain = zox_tst_psg_terrain;
    zox_setv(terrain, BlockScale, zox_tst_psg_scale);
    zox_setv(terrain, NodeDepth, 2);
    ChunkLinks links = { .value = create_int3_hashmap(1) };
    zox_set_ptr(terrain, ChunkLinks, links);
    zox_set_link(world, realm, TerrainLink, terrain);
    zox_tst_psg_chunk = spawn_chunk3_textured(world, prefab_chunk_textured, realm, terrain, tilemap, 666,
        int3_zero, 2, zox_tst_psg_scale, 0, 2);
    const chunk_voxels voxels = chunk_voxels_of(world, zox_tst_psg_chunk);
    set_chunk_voxel(voxels, 2, byte3_zero, earth, 0);
    int3_hashmap_add(zox_getm(terrain, ChunkLinks)->value, int3_zero, zox_tst_psg_chunk);
}

// a realm, its terrain still loading, a game, a player starting and its camera: what the character spawn system asks for
static void zox_tst_player_spawn_fixture(ecs* world, entity* realm, entity* game, entity* player, entity* camera) {
    *realm = zox_tst_blocks_manager(world);
    set_FolderPath(world, *realm, "");
    zox_tst_psg_terrain = zox_new();
    zox_add(zox_tst_psg_terrain, Terrain);
    zox_add(zox_tst_psg_terrain, Loading);
    zox_set_parent(world, zox_tst_psg_terrain, *realm);
    *game = zox_new();
    zox_set_link(world, *game, RealmLink, *realm);
    *player = zox_new();
    zox_add(*player, Player);
    zox_add(*player, Player3);
    zox_set_parent(world, *player, *game);
    zox_setv(*player, PlayerState, zox_player_state_starting);
    zox_setv(*player, PlayerStateDirty, zox_dirty_end);
    zox_setv(*player, DeviceMode, zox_device_mode_none);
    *camera = zox_new();
    zox_setv(*camera, Position3D, float3_zero);
    zox_setv(*camera, Rotation3D, quaternion_identity);
    zox_set_link(world, *player, CameraLink, *camera);
}

static byte zox_tst_player_spawn_gate_ready(ecs* world) {
    static int stage;
    static entity realm;
    static entity game;
    static entity player;
    static entity camera;
    zox_tst_progress(stage);
    if (stage == 0) {
        zox_tst_player_spawn_fixture(world, &realm, &game, &player, &camera);
        zox_run(world, zox_id(player_begin_system));
        zox_tst_check(!zox_valid(zox_get_link(world, player, CharacterLink)), "the player character spawned while near chunks were still loading");
        zox_tst_check(zox_getv(player, PlayerState) == zox_player_state_starting, "the player left its starting state before near chunks were visible");
        stage++;
        return 0;
    }
    if (stage == 1) {
        zox_tst_player_spawn_gate_ground(world, realm);
        zox_remove(zox_tst_psg_terrain, Loading);
        zox_run(world, zox_id(player_begin_system));
        stage++;
        return 0;
    }
    if (stage == 2) {
        const entity character = zox_get_link(world, player, CharacterLink);
        if (!zox_valid(character)) {
            zox_log("[tst] fixture spawn blocked [%s], player state [%i]", zox_player_spawn_blocked, zox_getv(player, PlayerState));
        }
        zox_tst_check(zox_valid(character), "the real spawn system didn't create a character on the fixture ground");
        zox_tst_check(zox_getv(player, PlayerState) == zox_player_state_play_trigger, "the spawned player didn't advance to play trigger");
        if (zox_valid(character)) {
            const float3 at = zox_getv(character, Position3D);
            zox_tst_check(isfinite(at.x) && isfinite(at.y) && isfinite(at.z), "the fixture spawn position isn't finite");
            const int3 block = real_position_to_block_position(at, 0.5f);
            zox_tst_check(terrain_voxel_at(world, zox_tst_psg_terrain, block) == 0, "the fixture character spawned inside its floor");
            zox_tst_check(terrain_voxel_at(world, zox_tst_psg_terrain, int3_add(block, int3_down)) > 0,
                "the fixture character has no ground under it");
        }
        zox_delete(game);
        zox_delete(camera);
        zox_delete(realm);
        return 1;
    }
    return 1;
}

static void zox_tst_player_spawn_gate_check(ecs* world) {
    (void) world;
}

void zox_tsts_player_spawn_gate(ecs* world) {
    (void) world;
    zox_tst_add("player_spawn_gate", zox_tst_player_spawn_gate_ready, zox_tst_player_spawn_gate_check, 10);
    zox_tst_set_setup("player_spawn_gate", NULL, 1);
}

// the land: a floor of one layer over the chunk (4 x 4 blocks), the terrain's realm for the collisions, then the real spawn system
static void zox_tst_player_spawn_land(ecs* world, entity* realm, entity* game, entity* player, entity* camera) {
    zox_tst_player_spawn_fixture(world, realm, game, player, camera);
    zox_tst_player_spawn_gate_ground(world, *realm);
    zox_set_link(world, zox_tst_psg_terrain, RealmLink, *realm);
    const chunk_voxels floor = chunk_voxels_of(world, zox_tst_psg_chunk);
    for (byte x = 0; x < 4; x++) {
        for (byte z = 0; z < 4; z++) {
            set_chunk_voxel(floor, 2, (byte3) { x, 0, z }, zox_get(*realm, BlockLinks)->value[0], 0);
        }
    }
    zox_remove(zox_tst_psg_terrain, Loading);
    zox_run(world, zox_id(player_begin_system));
}

// tst: player_spawn, a player put on built land: the character is placed on its floor and settles, grounded, standing on it
//  - the land is a chunk of floor made by hand (as the gate has it) and the real spawn system, then the real physics
//  - it ends grounded, its block air with a solid one under it, above the floor and not out of the world
//  - run: bash bsh/tst.sh player_spawn (intermittent bugs: --repeat 5)
static entity zox_tst_psp_realm, zox_tst_psp_game, zox_tst_psp_camera, zox_tst_psp_player;

static byte zox_tst_player_spawn_land_ready(ecs* world) {
    zox_tst_step(1.0 / 60);
    if (fabs(zox_delta_time - 1.0 / 60) > 1e-9) {
        return 0;
    }
    if (!zox_tst_psp_player) {
        zox_tst_player_spawn_land(world, &zox_tst_psp_realm, &zox_tst_psp_game, &zox_tst_psp_player, &zox_tst_psp_camera);
        return 0;
    }
    const entity character = zox_get_link(world, zox_tst_psp_player, CharacterLink);
    zox_tst_waiting = zox_valid(character) ? "the character to be grounded" : "the character to spawn";
    return zox_valid(character) && zox_has(character, Grounded) && zox_getv(character, Grounded) == ground_state_grounded;
}

static void zox_tst_player_spawn_land_check(ecs* world) {
    const entity character = zox_get_link(world, zox_tst_psp_player, CharacterLink);
    zox_tst_check(zox_valid(character), "the player has no character");
    if (zox_valid(character)) {
        const float scale = zox_getv(zox_tst_psg_terrain, BlockScale);
        const float3 at = zox_getv(character, Position3D);
        zox_tst_check(isfinite(at.x) && isfinite(at.y) && isfinite(at.z), "the character's position isn't finite");
        // the floor is the chunk's bottom layer: it stands on its top, not in it or below it
        zox_tst_check(at.y >= scale - 0.01f, "the character is in or under the floor, y [%.3f] over [%.3f]", at.y, scale);
        const int3 block = real_position_to_block_position((float3) { at.x, at.y + scale * 0.0001f + 0.000001f, at.z }, scale);
        zox_tst_check(terrain_voxel_at(world, zox_tst_psg_terrain, block) == 0, "the character is inside a solid block at [%ix%ix%i]",
            block.x, block.y, block.z);
        int ground = 0;
        for (int i = 1; i <= 4 && !ground; i++) {
            ground = terrain_voxel_at(world, zox_tst_psg_terrain, int3_add(block, (int3) { 0, -i, 0 })) > 0;
        }
        zox_tst_check(ground, "the character isn't standing on ground, no solid block within 4 under [%ix%ix%i]", block.x, block.y, block.z);
    }
    zox_delete(zox_tst_psp_game);
    zox_delete(zox_tst_psp_camera);
    zox_delete(zox_tst_psp_realm);
}

void zox_tsts_player_spawn_land(ecs* world) {
    (void) world;
    zox_tst_add("player_spawn", zox_tst_player_spawn_land_ready, zox_tst_player_spawn_land_check, 10);
    zox_tst_set_setup("player_spawn", NULL, 1);
}
