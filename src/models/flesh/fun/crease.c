// creases: a skin sinks where two groups of muscle meet, so a body shows how it's put together with no line drawn for it. A group's two sides are
//  two: the middle of a chest, a belly or a seat is a crease too. The deeper the muscles lie under fat the less is seen
//  - strands with no group, and those in the body's middle, are what lies in a crease and have none of their own
//  - a muscle thin as its tendon makes none, so nothing is cut through at a knee or an ankle
#define crease_middle 0.02f             // how far off its middle a strand is on a side, in heads
#define crease_thin 0.03f               // a muscle as thin as this makes none, half its width in heads, one so much wider than that all of it
#define crease_full 0.045f

// how near p on a bone is to where two groups meet, 0 to 1 in it: across it's round, wide voxels to each side
static float skin_crease(const ModelStrands* strands, const int* nearby, int count, const ModelLimbs* limbs, float head, float3 p, int bone, float wide) {
    float away[group_end * 2], full[group_end * 2];     // each group's nearest muscle, and how much of a crease it makes
    for (byte i = 0; i < group_end * 2; i++) {
        away[i] = 1e6f;
        full[i] = 0;
    }
    const float middle = limbs->value[0].from.x;
    for (int i = 0; i < count; i++) {
        const ModelStrand* s = &strands->value[nearby[i]];
        const float side = (s->from.x + s->to.x) * 0.5f - middle;
        if (s->group && !s->hole && fabsf(side) > crease_middle * head && pad_reaches(limbs, s->bone, bone)) {
            const byte own = s->group * 2 + (side > 0);
            const float off = strand_distance(s, p);
            if (off < away[own]) {
                away[own] = off;
                full[own] = clampf(((s->width.x + s->width.y) * 0.5f - crease_thin * head) / (crease_full * head), 0, 1);
            }
        }
    }
    byte first = 0, next = 0;
    for (byte i = 1; i < group_end * 2; i++) {
        if (away[i] < away[first]) {
            next = first;
            first = i;
        } else if (away[i] < away[next] || next == first) {
            next = i;
        }
    }
    const float across = (away[next] - away[first]) / wide, under = fmaxf(0, away[first]) / (2 * wide);
    if (across >= 1 || under >= 1) {
        return 0;
    }
    const float x = 1 - across * across;
    return x * x * (1 - under) * fminf(full[first], full[next]);
}
