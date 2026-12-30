entity spawn_realm_item_equip(
    ecs *world,
    entity realm,
    entity model,
    entity texture,
    const char* name,
    byte slot_type)
{
    entity e = spawn_realm_item2(
        world,
        prefab_item,
        name);
    zox_make_prefab(e);
    zox_set_parent(world, e, realm);
    zox_set_persistent_name(world, e, name);   // saved inventories name it by its path (saves)
    zox_add(e, EquipItem);
    zox_add(e, ItemVox);
    part_item_attachment_type(world, e, slot_type);
    zox_setv(e, SlotType, slot_type);
    zox_set_link(world, e, ModelLink, model);
    zox_link(world, e, TextureLink, texture);
    return e;
}

// gear made from a blueprint (a shirt), like body parts are (spawn_realm_blueprint_item, doc/features/body_equips.md)
//  - shape, out_model: spawn_realm_blueprint_item's
entity2 spawn_realm_item_equip_blueprint(
    ecs* world,
    entity realm,
    lint seed,
    byte model_depth,
    const char* name,
    byte slot_type,
    entity blueprint,
    entity shape,
    entity* out_model)
{
    const short length = octree_size(model_depth);
    const entity2 e = spawn_realm_blueprint_item(world, realm, 1, model_depth, blueprint, name, seed,
        byte2_single(length), slot_type, shape, out_model);
    zox_add(e.x, EquipItem);
    part_item_attachment_type(world, e.x, slot_type);
    return e;
}

// a cloth made round the body that wears it: its blueprint's nodes put it on the body's parts (models/wear), its item's model the
//  average body's
entity spawn_realm_item_wear(ecs* world, entity realm, lint seed, const char* name, byte slot_type, entity blueprint, entity shape, entity* out_model) {
    entity model = 0;
    // (a voxel of it a body's: a grid that holds a body)
    const entity2 e = spawn_realm_item_equip_blueprint(world, realm, seed, body_parts_depth() + 1, name, slot_type, blueprint, shape, &model);
    zox_add(model, WearModel);
    if (out_model) {
        *out_model = model;
    }
    return e.x;
}
