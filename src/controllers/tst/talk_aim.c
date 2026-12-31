// tst: talk_aim, who a player's character asks to talk to by a use (player_talk_system), on bare entities
//  - its body seen: the closest one with something to say in front of it, within its reach, not behind, too far or with
//    nothing to say; 3D, 2D from above (turned by Rotation2), a platformer (its flip)
//  - its ray first: on a block with a use in reach (a door) no one, the block is used; on a plain one, or a door out of
//    reach, the closest; on one with something to say them, whoever's closer
//  - first person: who its ray is on, whoever's closer; a hand's caster by its own ray, for its character
//  - no use, or no player's: no one
//  - run: bash bsh/tst.sh talk_aim
static entity zox_tst_ta_character;

static entity zox_tst_ta_other(ecs* world, byte speaks, float3 position, byte is_2d) {
    const entity e = zox_new();
    if (is_2d) {
        zox_setv(e, Position2, ((float2) { position.x, position.y }));
    } else {
        zox_setv(e, Position3D, position);
    }
    if (speaks) {
        zox_link(world, e, Dialogue, zox_id(Dialogue));     // any entity will do, dialogues reads it
    }
    return e;
}

// who the character targets once a caster has used, 0 if no one
static entity zox_tst_ta_asks(ecs* world, entity caster) {
    zox_setv(zox_tst_ta_character, Target, 0);
    zox_setv(caster, TriggerActionB, zox_dirty_active);
    zox_run(world, zox_id(player_talk_system));
    zox_setv(caster, TriggerActionB, 0);
    return zox_getv(zox_tst_ta_character, Target);
}

static void zox_tst_ta_is(ecs* world, const char* name, entity caster, entity expected) {
    const entity asked = zox_tst_ta_asks(world, caster);
    zox_tst_check(asked == expected, "%s: talks to [%lu], expected [%lu]", name, asked, expected);
}

// a chunk of a terrain with a plain block at 0 and a door at 1, no meshes
static entity zox_tst_ta_blocks(ecs* world, entity* realm) {
    *realm = zox_tst_blocks_manager(world);
    const entity plain = zox_tst_blocks_add(world, *realm, zox_block_material_solid, color_white);
    const entity door = zox_tst_blocks_add(world, *realm, zox_block_material_solid, color_white);
    zox_add(door, BlockDoor);
    const entity terrain = zox_new(), chunk = zox_ins(world, prefab_chunk);
    zox_set_parent(world, terrain, *realm);
    zox_setv(terrain, BlockScale, 1);
    zox_setv(terrain, NodeDepth, 2);
    ChunkLinks links = { .value = create_int3_hashmap(1) };
    zox_set_ptr(terrain, ChunkLinks, links);
    zox_set_parent(world, chunk, terrain);
    zox_setv(chunk, ChunkPosition, int3_zero);
    zox_setv(chunk, NodeDepth, 2);
    zox_set(chunk, ChunkBlocks, { 0 });
    const chunk_voxels voxels = chunk_voxels_of(world, chunk);
    set_chunk_voxel(voxels, 2, byte3_zero, plain, 0);
    set_chunk_voxel(voxels, 2, (byte3) { 1, 0, 0 }, door, 0);
    int3_hashmap_add(zox_getm(terrain, ChunkLinks)->value, int3_zero, chunk);
    return chunk;
}

static void zox_tst_ta_ray(ecs* world, entity caster, byte result, entity hit, byte x, float distance) {
    RaycastVoxelData ray = { 0 };
    ray.result = result;
    ray.chunk = hit;
    ray.positionl = (byte3) { x, 0, 0 };
    ray.distance = distance;
    zox_set_ptr(caster, RaycastVoxelData, ray);
}

static void zox_tst_talk_aim_check(ecs* world) {
    // far from any other in the world
    const float3 at = { 7000, 7000, 0 };
    const entity player = zox_new(), camera = zox_new(), character = zox_tst_ta_character = zox_new();
    zox_setv(player, PlayerState, zox_player_state_paused);     // no one answers here (tst dialogue_talk)
    zox_setv(camera, CameraState, zox_camera_state_third_person);
    zox_set_link(world, character, CameraLink, camera);
    zox_add(character, Character3);
    zox_setv(character, Position3D, at);
    zox_setv(character, Rotation3D, quaternion_identity);      // +z ahead
    zox_setv(character, RaycastRange, 3);
    zox_setv(character, Target, 0);
    entity others[] = {
        zox_tst_ta_other(world, 1, float3_add(at, (float3) { 0.5f, 0, 2 }), 0),
        zox_tst_ta_other(world, 1, float3_add(at, (float3) { 0, 0, -1 }), 0),       // behind
        zox_tst_ta_other(world, 0, float3_add(at, (float3) { 0, 0, 1 }), 0),        // nothing to say
        zox_tst_ta_other(world, 1, float3_add(at, (float3) { 0, 0, 2.5f }), 0),     // further
    };
    zox_tst_ta_is(world, "no player's", character, 0);
    zox_set_link(world, character, PlayerLink, player);
    zox_tst_ta_is(world, "third person", character, others[0]);
    entity realm;
    const entity chunk = zox_tst_ta_blocks(world, &realm);
    zox_tst_ta_ray(world, character, rayhit_terrain, chunk, 1, 2);
    zox_tst_ta_is(world, "third person, its ray on a door", character, 0);
    zox_tst_ta_ray(world, character, rayhit_terrain, chunk, 1, 4);
    zox_tst_ta_is(world, "a door out of reach", character, others[0]);
    zox_tst_ta_ray(world, character, rayhit_terrain, chunk, 0, 2);
    zox_tst_ta_is(world, "a plain block", character, others[0]);
    zox_tst_ta_ray(world, character, rayhit_character, others[3], 0, 2);
    zox_tst_ta_is(world, "third person, its ray on one further", character, others[3]);
    zox_tst_ta_ray(world, character, rayhit_character, others[2], 0, 2);
    zox_tst_ta_is(world, "its ray on one with nothing to say", character, others[0]);
    zox_tst_ta_ray(world, character, rayhit_none, 0, 0, 0);
    zox_delete(realm);
    zox_setv(character, RaycastRange, 1.5f);
    zox_tst_ta_is(world, "out of reach", character, 0);
    zox_setv(camera, CameraState, zox_camera_state_first_person);
    zox_setv(character, RaycastVoxelData, { 0 });
    zox_tst_ta_is(world, "first person, its ray on no one", character, 0);
    zox_getm(character, RaycastVoxelData)->result = rayhit_character;
    zox_getm(character, RaycastVoxelData)->chunk = others[3];
    zox_tst_ta_is(world, "first person", character, others[3]);
    const entity hand = zox_new();
    zox_set_link(world, hand, CharacterLink, character);
    zox_setv(hand, RaycastVoxelData, { 0 });
    zox_getm(hand, RaycastVoxelData)->result = rayhit_character;
    zox_getm(hand, RaycastVoxelData)->chunk = others[1];
    zox_tst_ta_is(world, "a hand", hand, others[1]);
    zox_setv(character, Target, 0);
    zox_run(world, zox_id(player_talk_system));
    zox_tst_check(!zox_getv(character, Target), "nothing used, it talks");
    zox_delete(hand);
    zox_delete(character);
    for (uint i = 0; i < 4; i++) {
        zox_delete(others[i]);
    }
    // 2D: its terrain's tiles half a metre, reached 2.5 of them away
    const entity character2 = zox_tst_ta_character = zox_new(), land = zox_new();
    zox_setv(land, Scale1, 0.5f);
    zox_add(character2, Character2D);
    zox_setv(character2, Position2, ((float2) { at.x, at.y }));
    zox_setv(character2, Target, 0);
    zox_set_link(world, character2, TerrainLink, land);
    zox_set_link(world, character2, PlayerLink, player);
    zox_set_link(world, character2, CameraLink, camera);
    zox_setv(camera, CameraState, zox_camera_state_2D);
    const entity left = zox_tst_ta_other(world, 1, float3_add(at, (float3) { -1, 0, 0 }), 1);
    const entity right = zox_tst_ta_other(world, 1, float3_add(at, (float3) { 1.2f, 0, 0 }), 1);
    const entity up = zox_tst_ta_other(world, 1, float3_add(at, (float3) { 0, 1.2f, 0 }), 1);
    const entity down = zox_tst_ta_other(world, 1, float3_add(at, (float3) { 0, -1.3f, 0 }), 1);
    zox_setv(character2, Rotation2, 0);
    zox_tst_ta_is(world, "from above, facing right", character2, right);
    zox_setv(character2, Rotation2, -90 * degreesToRadians);
    zox_tst_ta_is(world, "from above, facing up", character2, up);
    zox_setv(character2, Rotation2, 90 * degreesToRadians);
    zox_tst_ta_is(world, "from above, down past its reach", character2, 0);
    zox_setv(character2, Gravity2D, ((float2) { 0, -10 }));
    zox_setv(character2, FlipX, 0);
    zox_tst_ta_is(world, "a platformer facing right", character2, right);
    zox_setv(character2, FlipX, 1);
    zox_tst_ta_is(world, "a platformer facing left", character2, left);
    const entity gone[] = { character2, land, left, right, up, down, camera, player };
    for (uint i = 0; i < sizeof(gone) / sizeof(*gone); i++) {
        zox_delete(gone[i]);
    }
}
