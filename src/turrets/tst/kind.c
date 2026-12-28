// A fixture: a kind of turret in the all air chunk's realm (air_chunk.c), its base and head one plain cube model
typedef struct {
    byte stage;
    byte index;
    entity block;
    entity item;
    entity user;
    entity head;
    entity foes[2];
    float highest;      // a kick's
    entity player;
    byte data[turret_data_length];      // read back from its chunk's file, kept bytes of it
    byte kept;
} zox_tst_turret;
zoxc(TstTurret, zox_tst_turret);
#define zox_tst_turret_motor ((float2) { 3, 12 })

// a test's state, on its realm, 0 the frame it's made
static zox_tst_turret* zox_tst_turret_state(ecs* world, entity realm) {
    if (!zox_has(realm, TstTurret)) {
        zox_setv(realm, TstTurret, ((zox_tst_turret) { 0 }));
        return NULL;
    }
    return &zox_getm(realm, TstTurret)->value;
}

// what it shoots with: a shot a third of a second
#define zox_tst_turret_damage 1.0f
static entity zox_tst_turret_skill(ecs* world, entity realm, float range) {
    const entity e = zox_prefab_variant(world, prefab_skill_shoot);
    zox_set_parent(world, e, realm);
    zox_setv(e, SkillDamage, zox_tst_turret_damage);
    zox_setv(e, SkillDamageMax, zox_tst_turret_damage);
    zox_setv(e, SkillRange, range);
    skill_set_cast(world, e, 0, 0.33f);
    return e;
}

static entity zox_tst_turret_kind(ecs* world, entity realm, float range) {
    const entity block = zox_tst_blocks_add(world, realm, zox_block_material_solid, color_white);
    const entity model = zox_tst_vox_models[zox_tst_vox_single];
    zox_add(block, BlockVox);
    zox_setv(block, BlockModel, zox_block_vox);
    zox_setv(block, BlockLightPass, 1);
    zox_link(world, block, BlockPrefabLink, prefab_block_vox_instanced);
    zox_link(world, block, ModelLink, model);
    block_set_turret(world, block, model, zox_tst_turret_skill(world, realm, range), range, zox_tst_turret_motor);
    return block;
}

// what's under e with a tag, 0 none
static entity zox_tst_turret_under(ecs* world, entity e, entity tag) {
    return zox_valid(e) ? zox_get_child_by_id(world, e, tag) : 0;
}

// the block vox at a voxel, 0 none
static entity zox_tst_turret_vode(ecs* world, entity chunk, byte3 at) {
    const VoxelNode* node = get_VoxelNode(zox_get(chunk, VoxelNode), zox_getv(chunk, NodeDepth), at);
    return node && is_linked_VoxelNode(node) ? get_entity_VoxelNode(node) : 0;
}

static inline entity zox_tst_turret_head(ecs* world, entity turret) {
    return zox_tst_turret_under(world, zox_tst_turret_under(world, turret, zox_id(TurretPart)), zox_id(TurretHead));
}
