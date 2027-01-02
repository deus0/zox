// what's drawn on a body's cloth, on the wear steps' grid (sys/worker.c): by a part of the body, or along where the cloth ends on one

// the box of all of a body's parts of a kind, 0 if it has none
static byte wear_part_box(ecs* world, const wear_body* body, byte part, int3* low, int3* high) {
    *low = int3_single(wear_no_end);
    *high = int3_zero;
    for (int i = 0; i < body->count; i++) {
        if (wear_part(body->slots[i]) == part && zox_valid(body->voxes[i])) {
            *low = int3_min_each(*low, body->at[i]);
            *high = int3_max_each(*high, int3_add(body->at[i], combine_entry_size(world, body->voxes[i], body->depths[i], body->heights[i])));
        }
    }
    return low->x < high->x;
}

static void wear_mark_part(ecs* world, wear_grid* g, const StackRun* s) {
    const byte part = model_byte_input(s, zox_id(PinWearPart)), voxel = model_byte_input(s, zox_id(PinA)), fill = model_byte_input(s, zox_id(PinWearFill));
    const float3* from = stack_input(s, zox_id(PinWearFrom), zox_id(Float3Value));
    const float3* to = stack_input(s, zox_id(PinWearTo), zox_id(Float3Value));
    const float taper = clampf(wear_number(s, zox_id(PinWearTaper)), -1, 1);
    int3 low, high, first, end;
    if (!from || !to || !wear_part_box(world, g->body, part, &low, &high)) {
        return;
    }
    byte entry = 0;
    for (int i = 0; i < g->body->count && !entry; i++) {
        entry = wear_part(g->body->slots[i]) == part ? i + 1 : 0;
    }
    for (byte a = 0; a < 3; a++) {
        const int start = (&low.x)[a], size = (&high.x)[a] - start, most = (&g->size.x)[a];
        (&first.x)[a] = int_clamp(start + (int) lroundf((&from->x)[a] * size), 0, most - 1);
        (&end.x)[a] = int_clamp(start + (int) lroundf((&to->x)[a] * size), (&first.x)[a] + 1, most);
    }
    // (across it's not whole voxels: both sides of a front alike)
    const float middle = low.x + (from->x + to->x) * 0.5f * (high.x - low.x), half = (to->x - from->x) * 0.5f * (high.x - low.x);
    int3 p;
    for (p.y = first.y; p.y < end.y; p.y++) {
        const float up = (p.y + 0.5f - first.y) / (end.y - first.y);
        const float wide = float_max(0.5f, half * (1 - fabsf(taper) * (taper > 0 ? 1 - up : up)));
        for (p.x = int_max(0, (int) floorf(middle - wide)); p.x < g->size.x && p.x <= middle + wide; p.x++) {
            if (fabsf(p.x + 0.5f - middle) > wide) {
                continue;
            }
            for (p.z = first.z; p.z < end.z; p.z++) {
                const int i = wear_at(g, p);
                if (g->voxels[i]) {
                    g->voxels[i] = voxel;
                    g->parts[i] = voxel ? g->parts[i] : 0;
                } else if (fill && voxel && !g->flesh[i]) {
                    g->voxels[i] = voxel;
                    g->parts[i] = entry;
                }
            }
        }
    }
}

// a blueprint length in a body's voxels, one at least
static inline int wear_tall(float tall) {
    return int_max(1, wear_reach(tall));
}

// a thread's width
static inline int wear_thread_wide(void) {
    return wear_tall(0.5f);
}

static void wear_mark_edge(wear_grid* g, const StackRun* s) {
    const wear_body* body = g->body;
    const byte part = model_byte_input(s, zox_id(PinWearPart)), voxel = model_byte_input(s, zox_id(PinA)), high = model_byte_input(s, zox_id(PinWearEnd)), stitch = model_byte_input(s, zox_id(PinWearStitch));
    const int tall = wear_tall(wear_number(s, zox_id(PinWearTall)));
    const byte trunk = part == wear_chest || part == wear_hips;
    int limbs[wear_entries_max + 1], ends[wear_entries_max + 1];       // each entry's limb (the trunk one of them), -1 not of it
    limbs[0] = -1;
    for (int i = 0; i < body->count; i++) {
        const byte its = wear_part(body->slots[i]);
        limbs[i + 1] = trunk ? (its == wear_chest || its == wear_hips ? 0 : -1) : its == part ? wear_limb(body, i) : -1;
        ends[i] = high ? -1 : wear_no_end;
    }
    for (byte paint = 0; paint < 2; paint++) {
        int3 p;
        for (p.x = 0; p.x < g->size.x; p.x++)
        for (p.y = 0; p.y < g->size.y; p.y++)
        for (p.z = 0; p.z < g->size.z; p.z++) {
            const int i = wear_at(g, p), limb = limbs[g->parts[i]];
            if (limb < 0 || !g->voxels[i]) {
                continue;
            }
            if (!paint) {
                ends[limb] = high ? int_max(ends[limb], p.y) : int_min(ends[limb], p.y);
            } else if (high ? p.y > ends[limb] - tall : p.y < ends[limb] + tall) {
                g->voxels[i] = voxel;
                g->parts[i] = voxel ? g->parts[i] : 0;
            } else if (stitch && g->threads[i] > 1 && (high ? p.y > ends[limb] - tall - wear_thread_wide() : p.y < ends[limb] + tall + wear_thread_wide())) {
                g->voxels[i] = stitch;      // (three threads over, one under)
            }
        }
    }
}

// an edge node after a wear step has stitches
static byte wear_stitched(const StackRun* s) {
    ecs* world = s->world;
    byte stitched = 0;
    for (int i = (int) (s->step - s->stack->steps) + 1; i < s->stack->count && !stitched; i++) {
        const StackRun edge = { world, &s->stack->steps[i], NULL, 0, s->own, s->stack };
        stitched = zox_has(edge.step->node, ModelEdgeNode) && model_byte_input(&edge, zox_id(PinWearStitch));
    }
    return stitched;
}

// how many rows of the low end of part the edge nodes after a wear step hold tight, 0 none
static int wear_held(const StackRun* s, byte part) {
    ecs* world = s->world;
    int rows = 0;
    for (int i = (int) (s->step - s->stack->steps) + 1; i < s->stack->count && !zox_has(s->stack->steps[i].node, ModelWearNode); i++) {
        const StackRun edge = { world, &s->stack->steps[i], NULL, 0, s->own, s->stack };
        if (zox_has(edge.step->node, ModelEdgeNode) && model_byte_input(&edge, zox_id(PinWearHold)) && !model_byte_input(&edge, zox_id(PinWearEnd))) {
            const byte its = model_byte_input(&edge, zox_id(PinWearPart));
            const byte trunk = (its == wear_chest || its == wear_hips) && (part == wear_chest || part == wear_hips);
            rows = its == part || trunk ? int_max(rows, wear_tall(wear_number(&edge, zox_id(PinWearTall)))) : rows;
        }
    }
    return rows;
}
