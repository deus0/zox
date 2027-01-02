// what of a body cloth can be on, the one place a part's slot is turned into it: a new kind of body adds its slots here
//  (their names as a graph's file has them: wear_part_words, io/lines.c)
enum { wear_plain, wear_twill, wear_knit, wear_rib };       // how a cloth is woven (wear_weave_words)
enum { wear_nothing, wear_chest, wear_hips, wear_arm, wear_leg, wear_parts_count };

static inline byte wear_part(byte slot) {
    switch (slot) {
        case zox_slot_core: return wear_chest;
        case zox_slot_hips: return wear_hips;
        case zox_slot_lshoulder: case zox_slot_lbicep: case zox_slot_lforearm:
        case zox_slot_rshoulder: case zox_slot_rbicep: case zox_slot_rforearm: return wear_arm;
        case zox_slot_lthigh: case zox_slot_lcalf:
        case zox_slot_rthigh: case zox_slot_rcalf: return wear_leg;
        default: return wear_nothing;
    }
}

#define wear_entries_max 254
#define wear_given 255          // a cell of cloth given way
#define wear_no_end 100000

// a body's parts at rest, or those of it a cloth is made round, as its lists have them (chunks3's CombineList..)
typedef struct {
    entity voxes[wear_entries_max];
    int3 at[wear_entries_max];
    byte depths[wear_entries_max], heights[wear_entries_max], slots[wear_entries_max], parents[wear_entries_max];
    int count;
    int reach;              // the room left round them for the cloth
} wear_body;

byte wear_body_read(ecs* world, entity vox, wear_body* body) {
    body->count = 0;
    if (!zox_has(vox, CombineList) || !zox_has(vox, CombineSlots)) {
        return 0;
    }
    const CombineList* voxes = zox_get(vox, CombineList);
    const CombinePositions* positions = zox_get(vox, CombinePositions);
    const CombineDepths* depths = zox_get(vox, CombineDepths);
    const CombineHeights* heights = zox_get(vox, CombineHeights);
    const CombineParents* parents = zox_get(vox, CombineParents);
    const CombineSlots* slots = zox_get(vox, CombineSlots);
    const int count = int_min(voxes->length, wear_entries_max);
    if (positions->length != voxes->length || depths->length != voxes->length || heights->length != voxes->length ||
        parents->length != voxes->length || slots->length != voxes->length) {
        return 0;
    }
    for (int i = 0; i < count; i++) {
        body->voxes[i] = voxes->value[i];
        body->at[i] = ushort3_to_int3(positions->value[i]);
        body->depths[i] = depths->value[i];
        body->heights[i] = heights->value[i];
        body->parents[i] = parents->value[i];
        body->slots[i] = slots->value[i];
    }
    body->count = count;
    return 1;
}

// its lists onto a model
void wear_body_write(ecs* world, entity model, const wear_body* body) {
    CombineList voxes = { 0 };
    CombinePositions positions = { 0 };
    CombineDepths depths = { 0 };
    CombineHeights heights = { 0 };
    CombineParents parents = { 0 };
    CombineSlots slots = { 0 };
    for (int i = 0; i < body->count; i++) {
        add_to_CombineList(&voxes, body->voxes[i]);
        add_to_CombinePositions(&positions, int3_to_ushort3(body->at[i]));
        add_to_CombineDepths(&depths, body->depths[i]);
        add_to_CombineHeights(&heights, body->heights[i]);
        add_to_CombineParents(&parents, body->parents[i]);
        add_to_CombineSlots(&slots, body->slots[i]);
    }
    zox_set_ptr(model, CombineList, voxes);
    zox_set_ptr(model, CombinePositions, positions);
    zox_set_ptr(model, CombineDepths, depths);
    zox_set_ptr(model, CombineHeights, heights);
    zox_set_ptr(model, CombineParents, parents);
    zox_set_ptr(model, CombineSlots, slots);
    dispose_CombineList(&voxes);
    dispose_CombinePositions(&positions);
    dispose_CombineDepths(&depths);
    dispose_CombineHeights(&heights);
    dispose_CombineParents(&parents);
    dispose_CombineSlots(&slots);
}
