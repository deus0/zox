// tst: npc_copies, an npc told to a peer is the same one on another machine
//  - in one world: a villager and a monster as they spawn, told, deleted, then said by another peer
//  - each is of its kind, with its name, seed, genes, levels and its kind's stats, place and turn, in the realm and its land. It has no brain
//  - only the npc itself has an ID, so nothing under it is told, nor would be saved
//  - one given its genes, as a child is, comes with them, and as they change its copy's do too: one genome here, its seed's gone
//  - a hit on a copy does nothing yet
//  - one dies: its copy is dead. One caught is there no more
//  - run: bash bsh/tst.sh npc_copies
#define zox_tst_npc_copies_level 6

static byte zox_tst_npc_copies_ready(ecs* world) {
    entity realm, terrain;
    if (!zox_tst_npcs_ready(world, &realm, &terrain)) {
        return 0;
    }
    if (!zox_get_link(world, realm, TerrainLink)) {
        zox_link(world, realm, TerrainLink, terrain);
    }
    const entity level = zox_tst_realm_stat(world, realm, prefab_stat_level, zox_id(StatLevel));
    const entity health = zox_tst_realm_stat(world, realm, prefab_stat_state, zox_id(StatHealth));
    zox_each_link(world, realm, CharacterLinks, kind) {
        Genes genes = { 0 };
        initialize_Genes(&genes, 1);
        genes.value[0] = (Gene) { "height", 1, 2, 1, 2, zox_id(HeightFloat), 0 };
        zox_set_ptr(kind, Genes, genes);
        dispose_Genes(&genes);
        spawn_stat_level(world, kind, level, 3);
        spawn_stat_state(world, kind, health, 5, 5);
    }
    npc_kinds_share(world);
    return 1;
}

// as terrain_characters_spawn_system does
static entity zox_tst_npc_copies_spawn(ecs* world, entity kind, uint seed) {
    const entity e = spawn_character3_npc(world, kind, zox_tst_world_realm, zox_tst_world_terrain, seed, 0, 0, zox_tst_npc_void,
        quaternion_from_euler((float3) { 0, 2, 0 }), NULL);
    zox_setv(e, NpcMade, ((uint2) { seed, zox_tst_npc_copies_level }));
    zox_setv(e, LevelsRaise, zox_tst_npc_copies_level);
    share(world, e);
    return e;
}

static int zox_tst_npc_copies_ids(ecs* world, entity e) {
    int count = zox_has(e, ID) && zox_getv(e, ID);
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            count += zox_tst_npc_copies_ids(world, it.entities[i]);
        }
    }
    return count;
}

static void zox_tst_npc_copies_of(ecs* world, entity kind) {
    const uint seed = 4242;
    const entity to = zox_tst_sharing_peer(world), from = zox_tst_sharing_peer(world);
    zox_getv(from, SharePeer)->asked = 0;
    const entity npc = zox_tst_npc_copies_spawn(world, kind, seed);
    char name[64];
    snprintf(name, sizeof(name), "%s", zox_getv(npc, ZoxName));
    trees_buffer made = zox_tst_sharing_told(world, to);
    const ulong id = zox_getv(npc, ID);
    const float tall = zox_has(npc, HeightFloat) ? zox_getv(npc, HeightFloat) : 0;
    const entity second = zox_tst_npc_copies_spawn(world, kind, seed + 1);
    trees_buffer again = zox_tst_sharing_told(world, to);
    zox_log("[tst] [%s] is [%zu] bytes, another of its kind [%zu]", name, made.length, again.length);
    zox_tst_check(again.length <= 80, "one more npc is [%zu] bytes", again.length);
    free(again.data);
    zox_delete(second);
    zox_tst_check(zox_tst_npc_copies_ids(world, npc) == 1, "[%i] of it have an ID, not itself alone", zox_tst_npc_copies_ids(world, npc));
    zox_tst_check(!save_tree_owner(world, npc), "it's in a saved tree, which grows with its ID");
    // dressed after it was told of: what it wears isn't told, nor saved
    const entity worn = zox_new();
    zox_set_parent(world, worn, npc);
    save_identify_child(world, worn, npc);
    zox_run(world, zox_id(save_identify_system));
    zox_tst_check(!zox_has(worn, SaveIdentify) && zox_tst_npc_copies_ids(world, npc) == 1, "what it was given has an ID, it can't be told");
    zox_add(npc, Dead);
    trees_buffer died = zox_tst_sharing_told(world, to);
    npc_keep(world, npc);
    trees_buffer kept = zox_tst_sharing_told(world, to);
    zox_delete(npc);
    zox_tst_sharing_say(world, from, &made, made.length);
    const entity copy = resolve_entity_id(world, id);
    zox_tst_check(copy != 0, "[%s] didn't come", name);
    if (copy) {
        zox_tst_check(zox_getp(world, copy) == kind && zox_getv(copy, Seed) == seed && !strcmp(zox_getv(copy, ZoxName), name),
            "[%s] came as [%s] of seed [%lli]", name, zox_getv(copy, ZoxName), (long long) zox_getv(copy, Seed));
        zox_tst_check(character_stat_tagged(world, copy, zox_id(StatLevel), -1) == 3 && zox_has(copy, LevelsRaise) &&
            zox_getv(copy, LevelsRaise) == zox_tst_npc_copies_level, "[%s] hasn't its kind's stats, or its levels over them", name);
        zox_tst_check(tall >= 1 && zox_has(copy, HeightFloat) && zox_getv(copy, HeightFloat) == tall, "[%s] has other genes here", name);
        zox_tst_check(float3_equals(zox_getv(copy, Position3D), zox_tst_npc_void) &&
            fabsf(share_angle(share_facing_of(zox_getv(copy, Rotation3D)) - 2)) < 0.01f, "[%s] is somewhere else, or turned", name);
        zox_tst_check(zox_get_link(world, copy, TerrainLink) == zox_tst_world_terrain && zox_get_parent(world, copy) == zox_tst_world_realm,
            "[%s] isn't in its realm", name);
        zox_tst_check(!zox_has(copy, Npc) && !zox_has(copy, Jumper), "[%s] has a brain here too", name);
        const entity foe = zox_new();
        zox_tst_check(!damage_character(world, foe, copy, 0, 9, float3_zero) && character_stat_tagged(world, copy, zox_id(StatHealth), 0) == 5,
            "[%s] was hurt here, not where it lives", name);
        zox_delete(foe);
        zox_tst_sharing_say(world, from, &died, died.length);
        zox_tst_check(zox_has(copy, Dead), "[%s] lives on here", name);
        zox_run(world, zox_id(death_animation_system));
        zox_tst_check(zox_has(copy, MovementLocks) && zox_getv(copy, MovementLocks) & movement_lock_dead && zox_getv(copy, AnimationStart),
            "[%s] is dead here and goes on as it did", name);
        zox_tst_sharing_say(world, from, &kept, kept.length);
        zox_tst_check(!resolve_entity_id(world, id), "[%s] was caught and is still here", name);
    }
    zox_tst_check(!zox_has(from, ShareBroken), "what was said of [%s] can't be read", name);
    free(made.data);
    free(died.data);
    free(kept.data);
    zox_delete(to);
    zox_delete(from);
}

static void zox_tst_npc_genome_is(ecs* world, ulong id, byte value, const char* when) {
    const entity copy = resolve_entity_id(world, id), genome = copy ? genome_of(world, copy) : 0;
    int count = 0;
    if (copy) {
        zox_each_child(world, copy, zox_id(Genome), one) {
            count += one != 0;
        }
    }
    zox_tst_check(count == 1 && zox_get(genome, Genome)->length == 1 && zox_get(genome, Genome)->value[0] == value &&
        fabsf(zox_getv(copy, HeightFloat) - 1 - value / 255.0f) < 0.0001f, "%s: its copy has [%i] genomes, not that one", when, count);
}

static void zox_tst_npc_copies_given(ecs* world, entity kind) {
    const entity to = zox_tst_sharing_peer(world), from = zox_tst_sharing_peer(world);
    zox_getv(from, SharePeer)->asked = 0;
    const entity npc = zox_tst_npc_copies_spawn(world, kind, 77);
    const byte born = 210, changed = 30;
    genome_give(world, npc, &born, 1);
    trees_buffer made = zox_tst_sharing_told(world, to);
    const ulong id = zox_getv(npc, ID);
    genome_give(world, npc, &changed, 1);
    trees_buffer change = zox_tst_sharing_told(world, to);
    // one that had its seed's when it was told of
    const entity other = zox_tst_npc_copies_spawn(world, kind, 78);
    trees_buffer plain = zox_tst_sharing_told(world, to);
    const ulong other_id = zox_getv(other, ID);
    genome_give(world, other, &changed, 1);
    trees_buffer later = zox_tst_sharing_told(world, to);
    zox_log("[tst] one with genes given it is [%zu] bytes, a change of them [%zu], one's first [%zu]", made.length, change.length, later.length);
    zox_delete(npc);
    zox_delete(other);
    zox_tst_sharing_say(world, from, &made, made.length);
    zox_tst_npc_genome_is(world, id, born, "born with them");
    zox_tst_sharing_say(world, from, &change, change.length);
    zox_tst_npc_genome_is(world, id, changed, "changed");
    zox_tst_sharing_say(world, from, &plain, plain.length);
    zox_tst_sharing_say(world, from, &later, later.length);
    zox_tst_npc_genome_is(world, other_id, changed, "given after");
    zox_tst_check(!zox_has(from, ShareBroken), "what was said of them can't be read");
    trees_buffer* told[] = { &made, &change, &plain, &later };
    for (byte i = 0; i < 4; i++) {
        free(told[i]->data);
    }
    zox_delete(to);
    zox_delete(from);
}

static void zox_tst_npc_copies_check(ecs* world) {
    zox_tst_npc_copies_given(world, zox_tst_realm_humanoid(world, zox_tst_world_realm));
    zox_tst_npc_copies_of(world, zox_tst_realm_humanoid(world, zox_tst_world_realm));
    zox_tst_npc_copies_of(world, zox_tst_realm_kind(world, zox_tst_world_realm, zox_id(Monster)));
}
