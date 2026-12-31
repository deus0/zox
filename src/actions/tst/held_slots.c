// tst: held_slots, a weapon in each hand's held slot (fun/wield.c, doc/design/parts.md Held)
//  - a box body with arms (parts/tst/box_body.c), a held slot on each hand, a box blade of its own skill in each, with
//    a stat
//  - both on the back, one over the other, not inside each other; each drawn by its own skill, the other staying on the
//    back, then put back; the wearer's stat the same all the while
//  - then as one that leans on what it holds (LeansOnHeld): the right hand's in the hand with nothing picked, a weapon by
//    its skill, nothing leaned on once it's gone
//  - run: bash bsh/tst.sh held_slots
static byte zox_tst_hs_stage;
static int zox_tst_hs_frames;
static float zox_tst_hs_worn;       // the wearer's stat with both on its back
static entity zox_tst_hs_slots[2], zox_tst_hs_skills[2], zox_tst_hs_strength;

static void zox_tst_hs_realm(ecs* world, entity realm) {
    zox_tst_box_body_add(world, realm);
    zox_tst_box_arms_add(world, realm);
    entity_array_d* items = zox_children_collect(world, realm, zox_id(Item));
    const entity hand = find_slot_type(world, items->data, items->size, zox_slot_lhand);
    dispose_entity_array_d(items);
    const entity slot = spawn_part_slot_definition(world, hand, 0, zox_slot_held, body_anchor_back, int3_zero, 1, part_side_any);
    zox_add(slot, HeldSlot);
    zox_add(slot, SlotOnBack);
}

static void zox_tst_hs_wear(ecs* world, entity character) {
    const entity strength = zox_new();
    zox_make_prefab(strength);
    zox_add(strength, Stat);
    zox_add(strength, StatAttribute);
    zox_setv(strength, StatValue, 0);
    zox_tst_hs_strength = spawn_stat_attribute(world, character, strength, 1);
    const entity kinds[2] = { prefab_skill_melee, prefab_skill_shoot };
    for (byte i = 0; i < 2; i++) {
        const entity blade = zox_tst_box_part(world, zox_tst_world_realm, i ? "box blade" : "box spear", zox_slot_held,
            (int3) { 3, 20, 2 });
        zox_remove(blade, BodyPart);
        zox_add(blade, EquipItem);
        zox_add(blade, ItemVox);
        // (nothing meshes here: a triangle for the hand to hold)
        const entity mesh = get_max_model_mesh(world, zox_get_link(world, blade, ModelLink));
        resize_MeshIndicies(zox_getm(mesh, MeshIndicies), 3);
        resize_MeshVertices(zox_getm(mesh, MeshVertices), 3);
        resize_MeshColors(zox_getm(mesh, MeshColors), 3);
        zox_make_prefab(blade);
        zox_link(world, blade, WieldSkill, kinds[i]);
        spawn_stat_attribute(world, blade, strength, 3);
        zox_tst_hs_skills[i] = spawn_user_skill(world, character, kinds[i]);
        zox_set_link(world, zox_tst_hs_slots[i], DataLink, spawn_user_item(world, character, blade));
    }
}

static byte zox_tst_hs_drawn(ecs* world, byte i) {
    return zox_has(zox_tst_hs_slots[i], SlotDrawn);
}

// a slot's piece is on the body (its entry), the body built
static byte zox_tst_hs_on_body(ecs* world, byte i) {
    return zox_has(zox_tst_hs_slots[i], PartIndex) && zox_getv(zox_tst_hs_slots[i], PartIndex);
}

static void zox_tst_hs_pick(ecs* world, entity character, entity action) {
    zox_setv(character, ActiveAction, action);
    zox_setv(character, ActiveActionDirty, zox_dirty_trigger);
}

static byte zox_tst_held_slots_ready(ecs* world) {
    zox_tst_progress(zox_tst_hs_stage * 1000 + zox_tst_hs_frames++);
    if (zox_tst_hs_stage == 0) {
        if (zox_tst_world_ready(world)) {
            zox_tst_hs_realm(world, zox_tst_world_realm);
            zox_tst_hs_stage = 1;
        }
        return 0;
    }
    const entity character = zox_tst_body_ready(world, 0, (float3) { 0, 1000, 0 });
    if (!character || zox_getv(character, BodyDirty) != zox_generate_body_end) {
        return 0;
    }
    if (zox_tst_hs_stage == 1) {
        zox_tst_waiting = "a held slot on each hand";
        entity_array_d* slots = held_slots(world, character);
        const byte found = slots->size == 2;
        for (byte i = 0; found && i < 2; i++) {
            zox_tst_hs_slots[i] = slots->data[i];
        }
        dispose_entity_array_d(slots);
        if (found) {
            zox_tst_check(zox_getv(zox_get_parent(world, zox_tst_hs_slots[0]), SlotType) == zox_slot_lhand &&
                zox_getv(zox_get_parent(world, zox_tst_hs_slots[1]), SlotType) == zox_slot_rhand, "the slots aren't a hand's each");
            zox_tst_hs_wear(world, character);
            zox_setv(character, BodyDirty, zox_generate_body_start);
            zox_tst_hs_stage = 2;
        }
        return 0;
    }
    if (zox_tst_hs_stage == 2) {
        zox_tst_waiting = "both blades on the back";
        if (!zox_tst_hs_on_body(world, 0) || !zox_tst_hs_on_body(world, 1)) {
            return 0;
        }
        const ushort3 a = zox_getv(zox_tst_hs_slots[0], PartPosition), b = zox_getv(zox_tst_hs_slots[1], PartPosition);
        const ushort3 size = zox_getv(zox_tst_hs_slots[0], PartSize);
        zox_log("[tst] held_slots: on the back at [%i %i %i] and [%i %i %i], [%i] deep", a.x, a.y, a.z, b.x, b.y, b.z, size.z);
        zox_tst_check(abs(a.z - b.z) >= size.z, "on the back the two are inside each other");
        zox_tst_hs_worn = zox_getv(zox_tst_hs_strength, StatValue);
        zox_tst_check(zox_tst_hs_worn == 7, "with both worn strength is [%.1f], not 7", zox_tst_hs_worn);
    }
    // each drawn by its skill, the second as the first's put back
    const byte i = zox_tst_hs_stage - 3;
    if (zox_tst_hs_stage == 3 || zox_tst_hs_stage == 4) {
        zox_tst_waiting = "a blade drawn by its skill, the other on the back";
        if (!zox_tst_hs_drawn(world, i) || zox_tst_hs_drawn(world, !i) || zox_tst_hs_on_body(world, i) ||
            !zox_tst_hs_on_body(world, !i)) {
            return 0;
        }
    } else if (zox_tst_hs_stage == 5) {
        zox_tst_waiting = "both put back";
        if (!zox_tst_hs_on_body(world, 0) || !zox_tst_hs_on_body(world, 1)) {
            return 0;
        }
    }
    // one that leans on what it holds: its right hand's straight in it, nothing picked, its foot down; a weapon again by
    //  its skill; none there, nothing to lean on
    const entity skeleton = zox_get_link(world, character, SkeletonLink), hand = zox_get_link(world, skeleton, HandBoneLink);
    if (zox_tst_hs_stage == 6 || zox_tst_hs_stage == 7) {
        zox_tst_waiting = zox_tst_hs_stage == 6 ? "leaning on its right hand's" : "used as a weapon, not leaned on";
        if (!zox_tst_hs_drawn(world, 0) || zox_has(skeleton, LeanStick) != (zox_tst_hs_stage == 6) || !zox_valid(hand) ||
            !zox_valid(zox_get_child_by_id(world, hand, zox_id(HeldAction)))) {
            return 0;
        }
        zox_tst_check(!zox_tst_hs_drawn(world, 1), "its left hand's is out too");
    } else if (zox_tst_hs_stage == 8) {
        zox_tst_waiting = "nothing in its hand to lean on";
        if (zox_has(skeleton, LeanStick) || zox_tst_hs_drawn(world, 0) || !zox_valid(hand) ||
            zox_valid(zox_get_child_by_id(world, hand, zox_id(HeldAction)))) {
            return 0;
        }
        return 1;
    }
    const float strength = zox_getv(zox_tst_hs_strength, StatValue);
    zox_tst_check(strength == zox_tst_hs_worn, "at stage [%i] strength is [%.1f], not [%.1f]", zox_tst_hs_stage, strength,
        zox_tst_hs_worn);
    if (zox_tst_hs_stage == 5) {
        zox_add(character, LeansOnHeld);
    } else if (zox_tst_hs_stage == 7) {
        zox_delete(zox_get_link(world, zox_tst_hs_slots[0], DataLink));
    }
    zox_tst_hs_pick(world, character, zox_tst_hs_stage < 4 ? zox_tst_hs_skills[zox_tst_hs_stage - 2] :
        zox_tst_hs_stage == 6 ? zox_tst_hs_skills[0] : 0);
    zox_tst_hs_stage++;
    return 0;
}

void zox_tsts_held_slots(ecs* world) {
    (void) world;
    zox_tst_add("held_slots", zox_tst_held_slots_ready, NULL, 30);
    zox_tst_set_setup("held_slots", zox_tst_world_setup, 1);
}
