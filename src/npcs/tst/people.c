// A fixture: characters for the npcs' tests, in a realm of the test's own (world_only.c: no game, no player)
//  - zox_tst_npcs_ready: a villager and a monster kind, each just a collider a person's size, for a test that needs
//    someone there
//  - zox_tst_npc_bodies_ready: the villager with a body of boxes (parts/tst/box_body.c), for a test of the body itself
//  - spawned in the void nothing streams near them (zox_tst_npc_void); register with zox_tst_set_setup(name, NULL, 1)
#define zox_tst_npc_void ((float3) { 0, 1000, 0 })
static byte zox_tst_npc_kinds_added = 0;

// a kind of character of the realm, a collider and what the test tags it
static entity zox_tst_npc_kind(ecs* world, entity realm, entity prefab, const char* name, entity tag, byte chance) {
    const entity e = spawn_character3_meta(world, prefab, realm, zox_getv(realm, Seed), name, chance);
    zox_setv(e, BlockScale, 0.5f);
    zox_setv(e, Bounds3D, ((float3) { 0.2f, 0.45f, 0.2f }));
    zox_add_id(e, tag);
    zox_link(world, realm, CharacterLinks, e);
    return e;
}

// the realm's last kind with a tag, 0 if it has none
static inline entity zox_tst_realm_kind(ecs* world, entity realm, entity tag) {
    entity found = 0;
    zox_each_link(world, realm, CharacterLinks, meta) {
        if (zox_has_id(meta, tag)) {
            found = meta;
        }
    }
    return found;
}

// the realm's humanoid character prefab, a villager
static inline entity zox_tst_realm_humanoid(ecs* world, entity realm) {
    return zox_tst_realm_kind(world, realm, zox_id(Villager));
}

static byte zox_tst_npc_kinds_ready(ecs* world, entity* realm, entity* terrain, byte body) {
    if (!zox_tst_world_ready(world)) {
        return 0;
    }
    *realm = zox_tst_world_realm;
    *terrain = zox_tst_world_terrain;
    if (!zox_tst_npc_kinds_added) {
        zox_tst_npc_kinds_added = 1;
        prefab_characters3_add_voxels(world);   // they walk voxel terrain
        if (body) {
            zox_tst_box_body_add(world, *realm);
            zox_tst_box_arms_add(world, *realm);
        }
        zox_tst_npc_kind(world, *realm, body ? prefab_character3_skeleton_npc : prefab_character3_npc, "villager", zox_id(Villager), 1);
        zox_tst_npc_kind(world, *realm, prefab_character3_npc, "monster", zox_id(Monster), 1);
        zox_setv(*realm, CharactersChanceMax, 2);
    }
    zox_tst_waiting = "the realm's kinds of characters";
    return zox_valid(zox_tst_realm_humanoid(world, *realm));
}

static inline byte zox_tst_npcs_ready(ecs* world, entity* realm, entity* terrain) {
    return zox_tst_npc_kinds_ready(world, realm, terrain, 0);
}

static inline byte zox_tst_npc_bodies_ready(ecs* world, entity* realm, entity* terrain) {
    return zox_tst_npc_kinds_ready(world, realm, terrain, 1);
}
