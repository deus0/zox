// a skirt has no room between an arm and a leg right by it: that leg, and clothes on it, take its colour there. Not by a coat's tails, open ahead
#define wear_arm_by 4       // cells from one to the other, and two deep
static void wear_hang_dye(wear_grid* g, byte hips, int bottom, int top, int ahead) {
    int3 p;
    for (p.y = bottom; p.y < top; p.y++) {
        byte colour = 0;
        for (p.x = 0; p.x < g->size.x && !colour; p.x++)
        for (p.z = ahead; p.z < g->size.z && !colour; p.z++) {
            const int i = wear_at(g, p);
            colour = g->parts[i] == hips ? g->voxels[i] : 0;
        }
        for (p.x = 0; p.x < g->size.x && colour; p.x++)
        for (p.z = 0; p.z < g->size.z; p.z++) {
            const int at = wear_at(g, p);
            const byte part = g->flesh[at];
            byte leg = 0, arm = 0;
            for (int x = -wear_arm_by; x <= wear_arm_by && !g->voxels[at]; x++)
            for (int z = -wear_arm_by; z <= wear_arm_by; z++) {
                const int3 q = { p.x + x, p.y, p.z + z };
                const byte its = wear_inside(g, q) ? g->flesh[wear_at(g, q)] : 0;
                arm |= its && wear_by_arm(g->body, its - 1);
                leg |= its && abs(x) < 3 && abs(z) < 3 && wear_part(g->body->slots[its - 1]) == wear_leg;
            }
            if (arm && leg && (!part || wear_part(g->body->slots[part - 1]) == wear_leg)) {
                g->voxels[at] = colour;     // (of no part in the air: only clothes there take it)
                g->parts[at] = part;
            }
        }
    }
}

// What of a cloth hangs from the hips in pieces (a coat's tails, a skirt), each a chain of short bones: which bone each of its cells is of
//  - side by side round the hips, from behind on, as wide an angle each. One under the other as tall each: a short one has less of them
//  - as a part past those it was made round: the body has each as one of its own (WearHangs, parts' body_hangs_add)
static void wear_hang(ecs* world, wear_grid* g, entity model) {
    const byte hips = wear_hips_entry(g->body);
    const int pieces = g->hang_pieces, bones = g->hang_bones, count = pieces * bones;
    if (!hips || !count || g->body->count + count > wear_entries_max) {
        return;
    }
    int3 low, high, p;
    wear_part_box(world, g->body, wear_hips, &low, &high);
    const float2 middle = { (low.x + high.x - 1) * 0.5f, (low.z + high.z - 1) * 0.5f };
    const int top = wear_hang_top(g->body, hips);
    int bottom = top;
    const int cells = g->size.x * g->size.y * g->size.z;
    for (int i = 0; i < cells; i++) {
        bottom = g->voxels[i] && g->parts[i] == hips ? int_min(bottom, i / g->size.z % g->size.y) : bottom;
    }
    int3 leg_low, leg_high;
    if (wear_part_box(world, g->body, wear_leg, &leg_low, &leg_high)) {
        wear_hang_dye(g, hips, bottom, top, leg_high.z);
    }
    wear_hang_box boxes[wear_entries_max];
    for (int i = 0; i < count; i++) {
        boxes[i] = (wear_hang_box) { g->size, int3_zero, i % bones != 0 };
    }
    for (p.x = 0; p.x < g->size.x; p.x++)
    for (p.y = bottom; p.y < top; p.y++)
    for (p.z = 0; p.z < g->size.z; p.z++) {
        const int i = wear_at(g, p);
        if (!g->voxels[i] || g->parts[i] != hips) {
            continue;
        }
        const float round = atan2f(p.x - middle.x, middle.y - p.z) / (2 * (float) M_PI);
        const int piece = int_min(pieces - 1, (int) ((round < 0 ? round + 1 : round) * pieces)), its = piece * bones + (top - 1 - p.y) * bones / (top - bottom);
        g->parts[i] = g->body->count + 1 + its;
        boxes[its].low = int3_min_each(boxes[its].low, p);
        boxes[its].high = int3_max_each(boxes[its].high, int3_add(p, int3_one));
    }
    WearHangs* hangs = zox_getm(model, WearHangs);
    resize_WearHangs(hangs, count);
    memcpy(hangs->value, boxes, count * sizeof(wear_hang_box));
}
