// what a cloth's graph is made round of a body: the parts its wear nodes cover
typedef struct {
    float down[wear_parts_count];   // how much of each: the chest from its bottom up, the rest from their top down, 1 all of it
    float loose, fall, stiff, folds, flare;
    byte voxel, shade, joined, weave, thread;
} wear_look;

static float wear_number(const StackRun* s, entity role) {
    const float* value = stack_input(s, role, zox_id(FloatValue));
    return value ? *value : 0;
}

static wear_look wear_look_read(const StackRun* s) {
    return (wear_look) {
        .down = { 0, wear_number(s, zox_id(PinWearChest)), wear_number(s, zox_id(PinWearHips)),
            wear_number(s, zox_id(PinWearArms)), wear_number(s, zox_id(PinWearLegs)) },
        .loose = wear_number(s, zox_id(PinWearLoose)),
        .fall = wear_number(s, zox_id(PinWearFall)),
        .stiff = wear_number(s, zox_id(PinWearStiff)),
        .folds = wear_number(s, zox_id(PinWearFolds)),
        .flare = wear_number(s, zox_id(PinWearFlare)),
        .voxel = model_byte_input(s, zox_id(PinA)),
        .shade = model_byte_input(s, zox_id(PinWearShade)),
        .joined = model_byte_input(s, zox_id(PinWearJoined)),
        .weave = model_byte_input(s, zox_id(PinWearWeave)),
        .thread = model_byte_input(s, zox_id(PinWearThread)),
    };
}

// how far out it stands in a body's voxels: loose is in blueprint ones, as gear's sizes
static int wear_reach(float loose) {
    return (int) lroundf(ldexpf(loose, (int) body_parts_depth() - (int) nodegraph_max_depth));
}

// and the room it takes, its folds and flare too
static inline int wear_look_room(const wear_look* look) {
    return wear_reach(look->loose) + (wear_reach(look->loose) ? wear_reach(look->folds) + wear_reach(look->flare) : 0);
}

// the rows over a body a cloth can stand up to (a collar), blueprint ones as loose is
#define wear_over 3
static inline int wear_room_over(void) {
    return int_max(1, wear_reach(wear_over));
}

// an entry's limb: its first part of its kind (an arm's shoulder), up from it
static int wear_limb(const wear_body* body, int i) {
    const byte part = wear_part(body->slots[i]);
    for (int n = 0; n < body->count && body->parents[i] && wear_part(body->slots[body->parents[i] - 1]) == part; n++) {
        i = body->parents[i] - 1;
    }
    return i;
}

// an entry is an arm's or hangs from one (a hand)
static byte wear_by_arm(const wear_body* body, int i) {
    for (int n = 0; n < body->count && body->parents[i] && wear_part(body->slots[i]) != wear_arm; n++) {
        i = body->parents[i] - 1;
    }
    return wear_part(body->slots[i]) == wear_arm;
}

// the rows of each entry a look covers, none with low over high. Where it isn't cut it has no end: over a shoulder's top
static void wear_rows(const wear_body* body, const wear_look* look, int* low, int* high) {
    int tops[wear_entries_max], bottoms[wear_entries_max];
    for (int i = 0; i < body->count; i++) {
        tops[i] = -1;
        bottoms[i] = wear_no_end;
    }
    for (int i = 0; i < body->count; i++) {
        const int limb = wear_limb(body, i);
        tops[limb] = int_max(tops[limb], body->at[i].y + body->heights[i]);
        bottoms[limb] = int_min(bottoms[limb], body->at[i].y);
    }
    for (int i = 0; i < body->count; i++) {
        const byte part = wear_part(body->slots[i]);
        const float down = look->down[part];
        const int limb = wear_limb(body, i), top = tops[limb], bottom = bottoms[limb];
        const int cut = (int) lroundf((top - bottom) * float_min(1, down));
        low[i] = 1;
        high[i] = 0;
        if (down <= 0 || !cut) {
            continue;
        }
        if (part == wear_chest) {
            low[i] = bottom;
            high[i] = down >= 1 ? wear_no_end : bottom + cut - 1;
        } else if (body->at[i].y + body->heights[i] > top - cut) {
            // (hips with legs under them go on into those)
            low[i] = top - cut - (part == wear_hips && down >= 1 && look->down[wear_leg] > 0);
            high[i] = wear_no_end;
        }
    }
}

// the parts of a body that graph's wear nodes cover (and its arms, where some of it hangs beside them), in the order they're in, their places from a corner that leaves
//  room for the cloth. None if it has no wear node. corner: where that is on the body
void wear_select(ecs* world, entity graph, entity model, const wear_body* body, wear_body* worn, int3* corner) {
    worn->count = worn->reach = 0;
    const GraphStack* stack = zox_valid(graph) && zox_has(graph, GraphStack) ? zox_get(graph, GraphStack) : NULL;
    byte covered[wear_entries_max] = { 0 };
    int reach = 0;
    for (int i = 0; stack && i < stack->count; i++) {
        for (int j = 0; j < body->count && zox_has(stack->steps[i].node, ModelHangNode); j++) {
            covered[j] |= wear_by_arm(body, j);
        }
        if (!zox_has(stack->steps[i].node, ModelWearNode)) {
            continue;
        }
        const StackRun s = { world, &stack->steps[i], NULL, 0, model, stack };
        const wear_look look = wear_look_read(&s);
        int low[wear_entries_max], high[wear_entries_max];
        wear_rows(body, &look, low, high);
        for (int j = 0; j < body->count; j++) {
            covered[j] |= low[j] <= high[j];
        }
        reach = int_max(reach, wear_look_room(&look));
    }
    byte places[wear_entries_max + 1] = { 0 };
    int3 from = int3_single(wear_no_end);
    for (int j = 0; j < body->count; j++) {
        if (!covered[j]) {
            continue;
        }
        const int k = worn->count++;
        worn->voxes[k] = body->voxes[j];
        worn->at[k] = body->at[j];
        worn->depths[k] = body->depths[j];
        worn->heights[k] = body->heights[j];
        worn->slots[k] = body->slots[j];
        places[j + 1] = k + 1;
        from = int3_min_each(from, body->at[j]);
        // (the nearest above it that's covered too)
        byte parent = body->parents[j];
        for (int n = 0; n < body->count && parent && !places[parent]; n++) {
            parent = body->parents[parent - 1];
        }
        worn->parents[k] = places[parent];
    }
    worn->reach = reach;
    *corner = !worn->count ? int3_zero : (int3) { from.x - reach, from.y, from.z - reach };
    for (int k = 0; k < worn->count; k++) {
        worn->at[k] = int3_sub(worn->at[k], *corner);
    }
}

// how deep a model has to be to hold them and the cloth
byte wear_body_depth(ecs* world, const wear_body* worn) {
    int most = 1;
    for (int i = 0; i < worn->count; i++) {
        const int3 high = int3_add(worn->at[i], combine_entry_size(world, worn->voxes[i], worn->depths[i], worn->heights[i]));
        most = int_max(most, int_max(high.x + worn->reach, int_max(high.y + wear_room_over(), high.z + worn->reach)));
    }
    byte depth = 0;
    while (octree_size(depth) < most) {
        depth++;
    }
    return depth;
}
