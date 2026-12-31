// Wielding: a weapon (a sword) is in its user's held slot (HeldSlot), on the back, its skill (WieldSkill: a slash) on the action bar
//  - its skill picked, the hand reaches over the shoulder and draws it (bones zox_swing_draw, its mark the grab): its
//    slot is SlotDrawn, the weapon held in the hand, its skill used only once it's there (sys/activate.c)
//  - another picked, the hand puts it back the same way (an item picked: back at once, the hand free for it)
//  - its draw's time the weapon's WarmupTime

// a weapon's skill, its own or its kind's (a user's item is an instance of the realm's)
static inline entity wield_skill_of(ecs* world, entity weapon) {
    if (!zox_valid(weapon)) {
        return 0;
    }
    const entity skill = zox_get_link(world, weapon, WieldSkill);
    const entity kind = zox_get_prefab(world, weapon);
    return zox_valid(skill) ? skill : zox_valid(kind) ? zox_get_link(world, kind, WieldSkill) : 0;
}

// the held slot whose weapon an action uses (the action its skill), 0 none
static inline entity wield_slot(ecs* world, entity character, entity action) {
    entity found = 0;
    if (zox_valid(action)) {
        entity_array_d* slots = held_slots(world, character);
        for (size_t k = 0; k < slots->size && !found; k++) {
            const entity skill = wield_skill_of(world, zox_get_link(world, slots->data[k], DataLink));
            const byte uses = zox_valid(skill) && (action == skill || zox_get_prefab(world, action) == skill);
            found = uses ? slots->data[k] : 0;
        }
        dispose_entity_array_d(slots);
    }
    return found;
}

// the held slot whose weapon is out in the hand, 0 none
static inline entity wield_drawn(ecs* world, entity character) {
    entity_array_d* slots = held_slots(world, character);
    entity found = 0;
    for (size_t k = 0; k < slots->size && !found; k++) {
        found = zox_has(slots->data[k], SlotDrawn) ? slots->data[k] : 0;
    }
    dispose_entity_array_d(slots);
    return found;
}
// its hand's still on the way to the back's hilt (its mark not reached: past it, a new reach can begin)
static inline byte wield_drawing(ecs* world, entity character) {
    const entity skeleton = get_skeleton(world, character);
    return zox_valid(skeleton) && zox_getv(skeleton, SwingKind) == zox_swing_draw && !zox_getv(skeleton, SwingMark) &&
        zox_current_time - zox_getv(skeleton, SwingStart) < zox_getv(skeleton, SwingSpeed);
}

// its grip on the back, in its chest's rest space (the reach's target, bones/ik/sys/swing.c swing_reach_body): its
//  back slot's place in the body's voxels (PartPosition, PartSize, kept while it's drawn), up its middle by its own
//  offset (hung flipped, its grip above its middle), in the skeleton's space as bones are (parts/sys/bones.c
//  part_bone_spawn), from the chest's pivot; 0 if it's not known (a pose's reach instead)
static inline float3 wield_grip(ecs* world, entity character, entity back, entity weapon) {
    const entity skeleton = zox_get_link(world, character, SkeletonLink);
    const BoneLinks* bones = zox_valid(skeleton) && zox_has(skeleton, BoneLinks) ? zox_get(skeleton, BoneLinks) : NULL;
    if (!bones || !bones->length || !zox_has(character, BodySize) || !zox_has(back, PartPosition)) {
        return float3_zero;
    }
    const float scale = zox_getv(character, BlockScale);
    const float3 half = float3_scale(ushort3_to_float3(zox_getv(character, BodySize)), scale * 0.5f);
    const float3 corner = ushort3_to_float3(zox_getv(back, PartPosition));
    const float3 size = ushort3_to_float3(zox_getv(back, PartSize));
    const entity kind = zox_get_prefab(world, weapon);
    const int3 own = zox_has(weapon, ItemOffset) ? zox_getv(weapon, ItemOffset) :
        (zox_valid(kind) && zox_has(kind, ItemOffset) ? zox_getv(kind, ItemOffset) : int3_zero);
    const float up = (float) abs(gear_blueprint_to_body(own.y));
    const float3 voxel = { corner.x + size.x * 0.5f, corner.y + size.y * 0.5f + up, corner.z + size.z * 0.5f };
    const float3 grip = float3_sub(float3_scale(voxel, scale), half);
    return float3_sub(grip, zox_getv(bones->value[0], BonePosition));
}

// a held slot's draw (or put back) begun: the hand over the shoulder to its weapon's grip
static inline void wield_reach(ecs* world, entity character, entity slot, entity action) {
    const entity weapon = zox_get_link(world, slot, DataLink);
    const float time = zox_has(weapon, WarmupTime) ? zox_getv(weapon, WarmupTime) : 0.6f;
    skeleton_swing_begin(world, character, action, zox_current_time, time > 0 ? time : 0.6f, zox_swing_draw,
        wield_grip(world, character, slot, weapon));
}

// an item in its hand by its action: the action itself, or what's held for it
static inline byte action_holds_item(ecs* world, entity action) {
    return zox_valid(action) && (zox_has(action, Item) || zox_is_linked_any(world, action, ActionHeld));
}

// the held slot that ought to be out in the hand: its action's weapon's, else what it leans on (LeansOnHeld), 0 none
static inline entity wield_wanted(ecs* world, entity character, entity action) {
    const entity picked = wield_slot(world, character, action);
    if (picked || !zox_has(character, LeansOnHeld) || action_holds_item(world, action)) {
        return picked;
    }
    entity_array_d* slots = held_slots(world, character);
    const entity slot = slots->size && zox_valid(zox_get_link(world, slots->data[0], DataLink)) ? slots->data[0] : 0;
    dispose_entity_array_d(slots);
    return slot;
}
