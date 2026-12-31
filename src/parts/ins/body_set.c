// a body's part items, cut out of a body that one graph grows whole (models' flesh/sys/cut.c): items as a realm's own parts are, each where it was on that
//  body (body_anchor_cut). A kind of character has them by its BodySetLink
//  - which bone and side each part starts at and the slot it's for; a slot's left arm is at the low x and its left leg at the high x, a bone's left is the high x
typedef struct {
    byte2 part;
    byte slot, on;              // the slot of the part it goes on, its own for the first
    byte less;                  // how many depths under its body's it fits in
    const char* name;
} body_set_part;

static const body_set_part body_set_person[] = {
    { { body_chest, 0 }, zox_slot_core, zox_slot_core, 1, "chest" },
    { { body_head, 0 }, zox_slot_head, zox_slot_core, 1, "head" },
    { { body_hips, 0 }, zox_slot_hips, zox_slot_core, 1, "hips" },
    { { body_shoulder, 0 }, zox_slot_lshoulder, zox_slot_core, 2, "right shoulder" },
    { { body_shoulder, 1 }, zox_slot_rshoulder, zox_slot_core, 2, "left shoulder" },
    { { body_upper_arm, 0 }, zox_slot_lbicep, zox_slot_lshoulder, 2, "right upper arm" },
    { { body_upper_arm, 1 }, zox_slot_rbicep, zox_slot_rshoulder, 2, "left upper arm" },
    { { body_forearm, 0 }, zox_slot_lforearm, zox_slot_lbicep, 2, "right forearm" },
    { { body_forearm, 1 }, zox_slot_rforearm, zox_slot_rbicep, 2, "left forearm" },
    { { body_hand, 0 }, zox_slot_lhand, zox_slot_lforearm, 2, "right hand" },
    { { body_hand, 1 }, zox_slot_rhand, zox_slot_rforearm, 2, "left hand" },
    { { body_thigh, 1 }, zox_slot_lthigh, zox_slot_hips, 1, "left thigh" },
    { { body_thigh, 0 }, zox_slot_rthigh, zox_slot_hips, 1, "right thigh" },
    { { body_shin, 1 }, zox_slot_lcalf, zox_slot_lthigh, 1, "left calf" },
    { { body_shin, 0 }, zox_slot_rcalf, zox_slot_rthigh, 1, "right calf" },
    { { body_foot, 1 }, zox_slot_lfoot, zox_slot_lcalf, 2, "left foot" },
    { { body_foot, 0 }, zox_slot_rfoot, zox_slot_rcalf, 2, "right foot" },
};
#define body_set_person_count (sizeof(body_set_person) / sizeof(*body_set_person))

entity spawn_body_set(ecs* world, entity realm, const char* name, entity graph, lint seed) {
    const byte depth = body_whole_depth();
    const entity set = zox_new();
    zox_set_unique_name(set, name);
    set_ZoxName(world, set, name);
    zox_set_parent(world, set, realm);
    zox_add(set, BodySet);
    const entity whole = spawn_vox_unmeshed(world, set, name, depth);
    zox_setv(whole, Seed, seed);
    zox_setv(whole, Color, part_model_fill);
    model_graph_run(world, graph, whole);
    entity items[body_set_person_count];
    for (byte i = 0; i < body_set_person_count; i++) {
        const body_set_part* part = &body_set_person[i];
        const byte part_depth = int_max(0, depth - part->less);
        const entity model = spawn_vox_lods(world, set, part->name, part_depth, NULL);
        model_cut_from(world, model, whole, part->part);
        const entity item = spawn_realm_model_item(world, set, model, part_depth, part->name, byte2_single(octree_size(part_depth)), part->slot);
        zox_add(item, BodyPart);
        part_item_attachment(world, item, part->slot == zox_slot_core ? body_anchor_core : body_anchor_cut, int3_zero);
        items[i] = item;
        for (byte j = 0; j < i; j++) {
            if (body_set_person[j].slot == part->on) {
                spawn_part_slot_definition(world, items[j], item, part->slot, body_anchor_cut, int3_zero, 0, part_slot_side(part->slot));
            }
        }
    }
    return set;
}
