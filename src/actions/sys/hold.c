// a held item's turn in the (right) hand's rest space: its up (+y) along the thumb (-x), its front (-z) along the
//  fingers (-y), so it's upright in a fist thumb up (bones/ik ik_hand_rest_to_target)
static inline float4 held_item_rotation() {
    return ik_turn_to(float3_up, (float3) { 0, 0, -1 }, (float3) { -1, 0, 0 }, (float3) { 0, -1, 0 });
}

#define held_grip_curl 0.75f
#define held_item_density 250.0f        // kg a cubic metre of its box: an item doesn't fill it

// what a hand carries by the box of what's in it, none with an empty one: its arm's muscles hold it (bones/muscles)
static void hold_load(ecs* world, entity hand, float3 box) {
    if (zox_valid(hand)) {
        zox_setv(hand, HandLoad, fabsf(box.x * box.y * box.z) * held_item_density);
    }
}

// a hand's fingers closed round what has a grip (its kind's ItemOffset), open again without
static void hold_fingers(ecs* world, entity hand, entity kind) {
    const float curl = zox_valid(kind) && zox_has(kind, ItemOffset) ? held_grip_curl : 0;
    hand_bone_curl(world, hand, (float[5]) { curl, curl, curl, curl, curl });
}

// leaned on it hangs from the hand as a stick does: its longer end from its grip (its ItemOffset) down past the fingers
//  (-y), its front ahead with the thumb (-x)
static float4 leaned_item_rotation(ecs* world, entity meta) {
    const byte grip_low = zox_has(meta, ItemOffset) && zox_getv(meta, ItemOffset).y > 0;
    return ik_turn_to(grip_low ? float3_up : float3_down, float3_forward, float3_down, float3_left);
}

// the skeleton leans on it: from its grip to its foot, metres
static void hold_lean(ecs* world, entity skeleton, entity meta, float size) {
    const float along = item_mesh_size(world, meta, size).y * 0.5f + fabsf(item_mesh_held_offset(world, meta, size).y);
    zox_set(skeleton, LeanStick, { { along, 0 } });
}

// NOTE: Uses slot index to equip a new action
void active_action_hold_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    // TODO: If item changes?
    float scale = 0.125f;
    float3 hand_position = (float3) {
        0,
        0,
        -scale / 2.0f - 0.01f
    };
    float3 body_position = (float3) {
        -0.125f / 4,
        0.26f,
        0.16f
    };
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ActiveActionDirty);
    zox_sys_in(ActiveAction);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ActiveActionDirty, dirty);
        zox_sys_i(ActiveAction, aaction);
        if (dirty->value != zox_dirty_active) {
            continue;
        }
        // its weapon (fun/wield.c): drawn as its skill's picked, put back as another is (an item: back at once)
        //  - carrying something, that's what's held, its own put back as for any item
        const entity carried = zox_get_link(world, e, CarryLink);
        const entity stand_in = zox_valid(carried) ? zox_get_link(world, carried, ItemLink) :
            zox_valid(aaction->value) ? zox_get_link(world, aaction->value, ActionHeld) : 0;
        const byte item_picked = zox_valid(stand_in) || (zox_valid(aaction->value) && zox_has(aaction->value, Item));
        const entity picked = item_picked ? 0 : wield_wanted(world, e, aaction->value);
        entity drawn = wield_drawn(world, e);
        // leaning on it, no skill using it: in the hand from the start
        const byte leans = picked && wield_slot(world, e, aaction->value) != picked;
        if (drawn && item_picked) {
            zox_remove(drawn, SlotDrawn);
            zox_setv(e, BodyDirty, zox_generate_body_start);
            drawn = 0;
        } else if (leans && !drawn) {
            zox_add(picked, SlotDrawn);
            zox_setv(e, BodyDirty, zox_generate_body_start);
            drawn = picked;
        } else if (drawn != picked && !wield_drawing(world, e)) {
            wield_reach(world, e, picked ? picked : drawn, picked ? aaction->value : zox_get_link(world, drawn, DataLink));
        }
        // held: the item picked, else its weapon while it's out
        const entity held = item_picked ? (zox_valid(carried) ? carried : aaction->value) : drawn ? zox_get_link(world, drawn, DataLink) : 0;
        const entity meta = zox_valid(stand_in) ? stand_in : zox_valid(held) ? zox_getp(world, held) : 0;
        entity skeleton = zox_get_link(world, e, SkeletonLink);
        if (!zox_valid(skeleton)) {
            continue;
        }
        byte spawn_held = zox_valid(held);
        // its bones still to make: held once there's a hand (active_action_restore_system asks again)
        if (zox_has(skeleton, BoneLinks) && !zox_get(skeleton, BoneLinks)->length) {
            continue;
        }
        entity hand = zox_get_link(world, skeleton, HandBoneLink);
        entity bone_parent;
        if (zox_valid(hand)) {
            bone_parent = hand;
        } else {
            bone_parent = e;
            zox_logw("Character [%s] Missing Hand",
                zox_getn(e));
        }
        entity e2 = zox_get_child_by_id(
            world,
            bone_parent,
            zox_id(HeldAction));
        if (zox_valid(e2)) {
            if (dbg_log) {
                zox_log("Removing Held Item [%s]",
                    zox_getn(e2));
            }
            zox_delete(e2);
        } else {
            if (dbg_log) {
                zox_log("No HeldAction Model Found on [%s]",
                    zox_getn(e));
            }
        }
        if (zox_valid(hand)) {
            hold_fingers(world, hand, meta);
        }
        // its guard further out while it holds an item (bones/dat/swings.c swing_guard_held)
        if (spawn_held && !zox_has(skeleton, HoldingItem)) {
            zox_add(skeleton, HoldingItem);
        } else if (!spawn_held && zox_has(skeleton, HoldingItem)) {
            zox_remove(skeleton, HoldingItem);
        }
        if (zox_has(skeleton, LeanStick)) {
            zox_remove(skeleton, LeanStick);
        }
        hold_load(world, hand, float3_zero);
        if (!spawn_held) {
            continue;
        }
        // TODO: Spawn based on hand bone
        float3 position = zox_valid(hand) ?
            hand_position :
            body_position;
        // its model still meshing: held once it is (active_action_restore_system asks again), not a cube for now
        if (!item_mesh_ready(world, meta)) {
            continue;
        }
        // its voxels its holder's body voxels' size (BlockScale), the cubes lined up with the hand's
        const float size = item_held_size(world, meta, zox_has(e, BlockScale) ? zox_getv(e, BlockScale) : 0, scale);
        // in the palm: the hand rests in the anatomical position (its palm +z, its fingers -y, the right thumb -x,
        //  bones/ik ik_hand_rest_to_target), the item upright along the thumb, its front along the fingers, out of
        //  the palm by half its depth (a flat cookie sits closer than a block); it sat out of the hand's back (-z)
        float4 rotation = quaternion_identity;
        if (zox_valid(hand)) {
            rotation = leans ? leaned_item_rotation(world, meta) : held_item_rotation();
            const float3 turned = float4_rotate_float3(rotation, item_mesh_size(world, meta, size));
            //  (leaned on, its grip's in the palm whatever's wider: a guard)
            position = (float3) { 0, 0, (leans ? fminf(fabsf(turned.x), fabsf(turned.z)) : fabsf(turned.z)) / 2.0f + 0.01f };
            // its voxels' middle on the hand (a model needn't fill its grid), moved by its own offset (a sword's grip)
            position = float3_add(position, float4_rotate_float3(rotation, item_mesh_held_offset(world, meta, size)));
            // in the hand, not at its pivot: the bone sits at its joint (the wrist), its part's middle off it (at
            //  rest, so in the bone's own space), the item was on the wrist
            if (zox_has(hand, BoneCentre) && zox_has(hand, BonePosition)) {
                position = float3_add(position, float3_sub(zox_getv(hand, BoneCentre), zox_getv(hand, BonePosition)));
            }
        }
        // entity texture = zox_get_link(world, aaction->value, TextureLink);
        entity mesh = spawn_item_mesh(world, bone_parent, meta, size);
        /*if (zox_valid(texture)) {
            e2 = spawn_cube_textured(
                world,
                prefab_cube_textured,
                texture,
                float3_zero,
                scale);
        } else {
            e2 = spawn_cube(
                world,
                prefab_cube,
                float3_zero,
                scale);
        }
        zox_set_parent(world, e2, bone_parent);*/
        if (mesh) {
            if (leans) {
                hold_lean(world, skeleton, meta, size);
            }
            zox_add(mesh, HeldAction);
            hold_load(world, hand, item_mesh_size(world, meta, size));
            zox_setv(mesh, LocalPosition3D, position);
            zox_setv(mesh, LocalRotation3D, rotation);
            // zox_setv(mesh, LocalScale1, scale);
            zox_add(mesh, DisableParentScale);
        }
        if (dbg_log) {
            zox_log("[%s] has Spawned Held Item [%s] at [%fx%fx%f]",
                zox_getn(e),
                zox_getn(aaction->value),
                position.x,
                position.y,
                position.z);
        }
    }
    zox_sys_on_end();
} zoxd_system(active_action_hold_system);

// the held item (or drawn weapon) is a child of the hand bone, so rebuilding the body's bones (parts changing) deletes
//  it: hold it again when the hand has none (the skeleton is there and its hand bone is made)
void active_action_restore_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ActiveAction);
    zox_sys_out(ActiveActionDirty);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ActiveAction, aaction);
        zox_sys_o(ActiveActionDirty, dirty);
        if (dirty->value || (!action_holds_item(world, aaction->value) && !wield_drawn(world, e) && !zox_is_linked_any(world, e, CarryLink) &&
            !(zox_has(e, LeansOnHeld) && wield_wanted(world, e, aaction->value)))) {
            continue;
        }
        entity skeleton = zox_get_link(world, e, SkeletonLink);
        if (!zox_valid(skeleton)) {
            continue;
        }
        entity hand = zox_get_link(world, skeleton, HandBoneLink);
        if (!zox_valid(hand) ||
            zox_valid(zox_get_child_by_id(world, hand, zox_id(HeldAction))))
        {
            continue;
        }
        dirty->value = zox_dirty_trigger;
    }
    zox_sys_on_end();
} zoxd_system(active_action_restore_system);
