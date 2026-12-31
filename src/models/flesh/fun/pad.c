// pads: how thick muscle or fat lies over what's under it, soft from its middle to nothing at its edge. All that lie over a place add up, so one
//  goes into the next with no crease between them

typedef struct {
    const ModelPads* pads;
    const ModelLimbs* limbs;
    int* nearby;
    int count;
    float thick;                // all of them together at most
} PadNear;

// a pad reaches over a joint and the one past it, never onto a hand held beside it
#define pad_joints 2

static byte pad_reaches(const ModelLimbs* limbs, int from, int to) {
    for (int i = 0, a = from; a >= 0 && i <= pad_joints; a = limbs->value[a].parent, i++) {
        for (int j = 0, b = to; b >= 0 && i + j <= pad_joints; b = limbs->value[b].parent, j++) {
            if (a == b) {
                return 1;
            }
        }
    }
    return 0;
}

// p from its middle, on its own side for one on both
static float3 pad_off(const ModelPad* pad, float3 p) {
    const float3 off = float3_sub(p, pad->middle);
    const float across = float3_dot(off, pad->across);
    return float3_sub(off, float3_scale(pad->across, pad->both && across < 0 ? 2 * across + pad->aside : pad->aside));
}

// how thick it is at p: all of it over its middle, nothing past its size. What's firm keeps its edge
//  - fat that hangs is let down by its own thickness: over that a slope, nearly straight, from where it starts
//    anyway, under it short and full to a foot it goes in at once, where a fold is. One that clings (hang 0) is the same dome both ways
#define pad_hang_round 0.25f        // how round a slope is where it starts, of its length
static float pad_thick(const ModelPad* pad, float3 p) {
    float3 off = pad_off(pad, p);
    off.y += pad->hang * pad->thick;
    const float along = float3_dot(off, pad->along), up = along * (pad->along.y < 0 ? -1 : 1), hang = clampf(pad->hang, 0, 1);
    const float y = up / (up > 0 ? pad->size.y + hang * pad->thick : pad->size.y * (1 - 0.75f * hang));
    const float hung = up > 0 ? (sqrtf(y * y + pad_hang_round * pad_hang_round) - pad_hang_round) / (sqrtf(1 + pad_hang_round * pad_hang_round) - pad_hang_round) : y * y;
    const float left = 1 - lerp(y * y, hung, hang) - fmaxf(0, float3_dot(off, off) - along * along) / (pad->size.x * pad->size.x);
    return left > 0 ? pad->thick * powf(left, lerp(2 - 1.35f * pad->firm, up > 0 ? 1 : 0.5f, hang)) : 0;
}

// those felt within reach of p, of wide's (0 all there are)
static void pads_find(PadNear* n, const PadNear* wide, float3 p, float reach) {
    n->count = n->thick = 0;
    for (int i = 0; i < (wide ? wide->count : n->pads->length); i++) {
        const int item = wide ? wide->nearby[i] : i;
        const ModelPad* pad = &n->pads->value[item];
        if (float3_length(pad_off(pad, p)) < reach + fmaxf(pad->size.x, pad->size.y) + fabsf(pad->hang * pad->thick)) {
            n->nearby[n->count++] = item;
            n->thick += fmaxf(0, pad->thick);
        }
    }
}

// what lies at p on a bone
static float pads_thick(const PadNear* n, float3 p, int bone) {
    float thick = 0;
    for (int i = 0; i < n->count && bone >= 0; i++) {
        const ModelPad* pad = &n->pads->value[n->nearby[i]];
        thick += pad_reaches(n->limbs, pad->bone, bone) ? pad_thick(pad, p) : 0;
    }
    return thick;
}
