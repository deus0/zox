// a copy that came, set up as its kind's spawn does, from its seed and its levels (sys/spawn.c). One that was dead already isn't seen
static void npc_copy_ready(ecs* world, entity e) {
    const entity kind = zox_getp(world, e), realm = zox_valid(kind) ? zox_get_parent(world, kind) : 0;
    if (!zox_valid(realm)) {
        zox_loge("an npc came of a kind that's in no realm here");
        return;
    }
    const uint2 made = zox_getv(e, NpcMade);
    char name[64];
    setup_character3(world, e, kind, realm, zox_get_link(world, realm, TerrainLink), made.x, 0, zox_has(e, Dead),
        zox_getv(e, Position3D), zox_getv(e, Rotation3D), npc_own_name(world, kind, made.x, name, sizeof(name)));
    movement_lock(world, e, npc_spawn_movement_locks(world, e));
    if (made.y) {
        zox_setv(e, LevelsRaise, made.y);
    }
    mesh_fade_in(world, e);
}

// one that was another machine's lives here now (ShareTaken): its home's its chunk's again, as its spawn has it (sys/spawn.c), so it isn't
//  made a second time. With its home not here it goes, as it does when that unloads, and is made there again
static void npc_copy_taken(ecs* world, entity e) {
    const entity terrain = zox_get_link(world, e, TerrainLink);
    if (!zox_valid(terrain) || !zox_has(e, HomePosition)) {
        npc_despawn(world, e);
        return;
    }
    const int3 place = real_position_to_chunk_position(zox_getv(e, HomePosition), octree_size(zox_getv(terrain, NodeDepth)),
        zox_getv(terrain, BlockScale));
    const entity home = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, place);
    if (!zox_valid(home) || zox_has(e, Dead)) {
        npc_despawn(world, e);
        return;
    }
    zox_link(world, home, ChunkCharacters, e);
    if (!zox_has(e, NpcHome)) {     // an elder or a merchant
        zox_set_link_internal(world, home, zox_has(e, Elder) ? zox_id(ElderLink) : zox_id(MerchantLink), e);
        zox_setv(e, DefaultBehaviour, zox_behaviour_idle);
    }
}
