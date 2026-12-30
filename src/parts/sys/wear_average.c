// the average body of a realm at rest, its parts' lists as a character's are (sys/combine.c), for a cloth with no wearer: its icon,
//  on the ground, in the editor (models/wear)
//  - its parts are the realm's own, placed by their slots' definitions, each its item's model (its first build)
typedef struct {
    const entity* items;        // its realm's
    uint count;
    wear_body body;
    byte waits;                 // a part's still being made
} average_body;

// a right side's part is its left's item
static inline byte average_slot_item(byte type) {
    return type >= zox_slot_rshoulder && type <= zox_slot_rhand ? type - (zox_slot_rshoulder - zox_slot_lshoulder) :
        type >= zox_slot_rthigh && type <= zox_slot_rfoot ? type - (zox_slot_rthigh - zox_slot_lthigh) : type;
}

static void average_part_add(ecs* world, average_body* a, entity item, byte type, byte anchor, int3 offset, byte parent, int3 parent_size) {
    const entity vox = item_get_max_depth_vox(world, item);
    if (!zox_valid(vox) || a->body.count == wear_entries_max) {
        return;
    }
    if (part_model_generating(world, vox)) {
        a->waits = 1;
        return;
    }
    const int3 size = get_item_model_size(world, item, vox);
    const int i = a->body.count++;
    a->body.voxes[i] = vox;
    a->body.at[i] = parent ? body_anchor_place(anchor, a->body.at[parent - 1], parent_size, size, gear_offset_to_body(offset), 0) : int3_zero;
    a->body.depths[i] = get_item_model_depth(world, item, vox);
    a->body.heights[i] = size.y;
    a->body.slots[i] = type;
    a->body.parents[i] = parent;
    const byte side = part_slot_side(type);
    iter it = zox_children(world, item);
    while (zox_children_next(it)) {
        for (int k = 0; k < it.count; k++) {
            const entity slot = it.entities[k];
            if (!zox_has(slot, PartSlot) || zox_has(slot, EquipSlot)) {
                continue;
            }
            const byte its = zox_getv(slot, SlotType), wanted = zox_getv(slot, PartSide);
            if (!wear_part(its) || (side != part_side_any && wanted != part_side_any && wanted != side)) {
                continue;
            }
            const entity linked = zox_get_link(world, slot, PartDefinitionLink);
            const entity next = zox_valid(linked) ? linked : find_slot_type(world, a->items, a->count, average_slot_item(its));
            if (zox_valid(next)) {
                average_part_add(world, a, next, its, zox_getv(slot, SlotAnchor), zox_getv(slot, PartOffset), i + 1, size);
            }
        }
    }
}

void wear_average_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity realm = zox_get_parent_by_id(world, e, zox_id(Realm));
        entity_array_d* items = zox_valid(realm) ? zox_children_collect(world, realm, zox_id(Item)) : create_entity_array_d(1);
        average_body average = { .items = items->data, .count = items->size };
        const entity chest = find_slot_type(world, items->data, items->size, zox_slot_core);
        if (zox_valid(chest)) {
            average_part_add(world, &average, chest, zox_slot_core, body_anchor_core, int3_zero, 0, int3_zero);
        } else {
            average.waits = zox_valid(realm) && zox_has(realm, GenerateBodies);      // (its parts are yet to be made)
        }
        dispose_entity_array_d(items);
        if (average.waits) {
            continue;
        }
        if (!zox_valid(chest)) {
            zox_loge("[wear] no body in the realm to make [%s] round", zox_sys_e_name);
        }
        wear_body worn;
        int3 corner;
        wear_select(world, zox_get_link(world, e, NodeGraphLink), e, &average.body, &worn, &corner);
        const byte depth = wear_body_depth(world, &worn);
        if (depth > zox_getv(e, NodeDepth)) {
            zox_loge("[wear] [%s] is [%i] deep, the body it's made round needs [%i]", zox_sys_e_name, zox_getv(e, NodeDepth), depth);
        }
        wear_body_write(world, e, &worn);
        zox_remove(e, WearAverage);
    }
    zox_sys_on_end();
} zoxd_system(wear_average_system);
