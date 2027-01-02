// flesh nodes' steps on their model: its bones (ModelLimbs), then what's on them (ModelFleshes, ModelCovers), then a skin node's voxels, a cube
//  of them a step, so a frame's budget (sys/stack.c) is passed by one at most

// a model about to run a graph with a skeleton: what a run keeps till its end; 1 if it was added now
static byte model_flesh_begin(ecs* world, entity model, entity graph) {
    if (!node_graph_has(world, graph, zox_id(ModelSkeletonNode)) || zox_has(model, ModelBody)) {
        return 0;
    }
    zox_set(model, ModelBody, { 0 });
    zox_add(model, ModelFleshes);
    zox_add(model, ModelPads);
    zox_add(model, ModelCovers);
    zox_add(model, ModelMarks);
    zox_add(model, ModelStrands);
    zox_add(model, ModelStrokes);
    zox_add(model, ModelSmooths);
    zox_add(model, ModelLocks);
    return 1;
}

static void model_flesh_end(ecs* world, entity model) {
    zox_remove(model, ModelBody);
    zox_remove(model, ModelFleshes);
    zox_remove(model, ModelPads);
    zox_remove(model, ModelCovers);
    zox_remove(model, ModelMarks);
    zox_remove(model, ModelStrands);
    zox_remove(model, ModelStrokes);
    zox_remove(model, ModelSmooths);
    zox_remove(model, ModelLocks);
}

static void model_skeleton_step(ecs* world, const StackRun* s, entity vox) {
    const SkeletonLook l = { .tall = limb_pin(s, zox_id(PinTall)), .heads = fmaxf(2, limb_pin(s, zox_id(PinHeads))), .legs = limb_pin(s, zox_id(PinLegs)),
        .knee = limb_pin(s, zox_id(PinKnee)), .ankle = limb_pin(s, zox_id(PinAnkle)), .neck = limb_pin(s, zox_id(PinNeck)),
        .shoulders = limb_pin(s, zox_id(PinShoulders)), .slope = limb_pin(s, zox_id(PinSlope)), .shoulders_back = limb_pin(s, zox_id(PinShouldersBack)), .hips = limb_pin(s, zox_id(PinHips)),
        .waist = limb_pin(s, zox_id(PinWaist)), .arms = limb_pin(s, zox_id(PinArms)), .elbow = limb_pin(s, zox_id(PinElbow)),
        .hand = limb_pin(s, zox_id(PinHand)), .foot = limb_pin(s, zox_id(PinFoot)), .frame = limb_pin(s, zox_id(PinFrame)),
        .arch = limb_pin(s, zox_id(PinArch)), .arms_out = limb_pin(s, zox_id(PinArmsOut)) + skeleton_fat_out * limb_pin(s, zox_id(PinFat)) * limb_pin(s, zox_id(PinFat)), .elbow_bend = limb_pin(s, zox_id(PinElbowBend)),
        .stance = limb_pin(s, zox_id(PinStance)), .toes_out = limb_pin(s, zox_id(PinToesOut)), .muscle = limb_pin(s, zox_id(PinMuscle)),
        .fat = limb_pin(s, zox_id(PinFat)), .fat_low = limb_pin(s, zox_id(PinFatLow)), .jaw = limb_pin(s, zox_id(PinJaw)),
        .ease = limb_pin(s, zox_id(PinEase)), .sway = limb_pin(s, zox_id(PinSway)) };
    const int side = octree_size(zox_getv(vox, NodeDepth));
    const float head = side * l.tall / l.heads;
    const SkeletonDraw draw = { zox_getm(vox, ModelLimbs), s->step->node, { side * 0.5f, 0, side * 0.5f }, head };
    skeleton_grow(&draw, &l);
    *zox_getm(vox, ModelBody) = (ModelBody) { head, l.shoulders, l.hips, l.waist, l.frame, l.muscle,
        limb_pin(s, zox_id(PinMuscleHigh)), l.fat, l.fat_low, l.jaw, limb_pin(s, zox_id(PinRibs)),
        limb_pin(s, zox_id(PinArmFrame)), limb_pin(s, zox_id(PinLegFrame)), limb_pin(s, zox_id(PinHipsTall)), limb_pin(s, zox_id(PinBust)) };     // read by the same frame's steps
}

// a list of its pins, their values; how many
static int flesh_pins(const StackRun* s, entity role, float* values, int most) {
    ecs* world = s->world;
    StackInput inputs[flesh_rings];
    const int count = stack_inputs(s, role, inputs, most);
    for (int i = 0; i < count; i++) {
        const float* value = stack_input_of(s, &inputs[i], zox_id(FloatValue));
        values[i] = value ? *value : 0;
    }
    return count;
}

// a strand's: the ones it hasn't are its last, none are 0
static void strand_pins(const StackRun* s, entity role, float* values, int most) {
    for (int i = flesh_pins(s, role, values, most); i < most; i++) {
        values[i] = i && role != zox_id(PinBow) ? values[i - 1] : 0;
    }
}

// a list of its pins spread evenly over a mass's rings; 0 if it has none
static byte flesh_rings_pin(const StackRun* s, entity role, float* rings) {
    float values[flesh_rings];
    const int count = flesh_pins(s, role, values, flesh_rings);
    for (int i = 0; i < flesh_rings && count > 0; i++) {
        const float at = (float) i * (count - 1) / (flesh_rings - 1);
        const int from = int_min(int_max(0, count - 2), (int) at);
        rings[i] = count == 1 ? values[0] : values[from] + (values[from + 1] - values[from]) * (at - from);
    }
    return count > 0;
}

// what a mass's widths are of, in heads: a chest's and hips' of their own joints' width, its waist's between them, a hand's and foot's of its
//  length; a neck's and limbs' are as thick as its frame
static float flesh_measure(const ModelBody* body, const ModelLimb* limb) {
    switch (limb->part) {
        case body_hips: return body->hips;
        case body_waist: return body->waist * (body->hips + body->shoulders) * 0.5f;
        case body_chest: return body->shoulders;
        case body_hand: case body_foot: return float3_distance(limb->from, limb->to) / body->head;
        case body_head: return 1;
        case body_upper_arm: case body_forearm: return body->frame * body->arm_frame;
        case body_thigh: case body_shin: return body->frame * body->leg_frame;
        default: return body->frame;
    }
}

// what's more of a body here than its bones and frame give: its muscle and its fat, high or low, in voxels
//  - the last of its fat shows most: from none to half of it is much the same person
static float flesh_more(const StackRun* s, const ModelBody* body) {
    return body->head * body->frame * (body->muscle *
        ((1 - body->muscle_high) * limb_pin(s, zox_id(PinMuscle)) + body->muscle_high * limb_pin(s, zox_id(PinMuscleHigh))) + body->fat * (0.5f + 0.5f * body->fat) *
        ((1 - body->fat_low) * limb_pin(s, zox_id(PinFat)) + body->fat_low * limb_pin(s, zox_id(PinFatLow))));
}

// its bone and its ways
static ModelFlesh flesh_along(const ModelLimb* limb, int bone) {
    ModelFlesh m = { .bone = bone, .from = limb->from, .length = float3_distance(limb->from, limb->to), .along = float3_normalize(float3_sub(limb->to, limb->from)) };
    // its front is where it looks, a foot's its top; out is to its own side
    const float3 look = limb->part == body_foot ? (float3) { 0, 1, 0 } : (float3) { 0, 0, 1 };
    m.front = float3_normalize(float3_sub(look, float3_scale(m.along, float3_dot(look, m.along))));
    m.across = float3_cross(m.along, m.front);
    if (m.across.x * (limb->side < 0 ? -1 : 1) < 0) {
        m.across = float3_scale(m.across, -1);
    }
    return m;
}

// a broad trunk's only a little deeper
static float flesh_deep(const ModelBody* body, const ModelLimb* limb, float measure) {
    return limb->part == body_hips || limb->part == body_waist || limb->part == body_chest ? sqrtf(measure * body->head) : measure;
}

static ModelFlesh model_flesh_on(const StackRun* s, const ModelBody* body, const ModelLimbs* limbs, int bone) {
    const ModelLimb* limb = &limbs->value[bone];
    const float head = body->head, measure = flesh_measure(body, limb) * head;
    const float deep = flesh_deep(body, limb, measure), more = head * body->jaw * limb_pin(s, zox_id(PinJaw)) + flesh_more(s, body);
    ModelFlesh m = flesh_along(limb, bone);
    m.start = limb_pin(s, zox_id(PinStart));
    m.finish = limb_pin(s, zox_id(PinFinish));
    m.blend = limb_pin(s, zox_id(PinBlend)) * head;
    m.round = limb_pin(s, zox_id(PinRound));
    m.square = limb_pin(s, zox_id(PinSquare));
    flesh_rings_pin(s, zox_id(PinWidth), m.width);
    if (!flesh_rings_pin(s, zox_id(PinDepth), m.depth)) {
        memcpy(m.depth, m.width, sizeof(m.depth));
    }
    flesh_rings_pin(s, zox_id(PinPush), m.push);
    flesh_rings_pin(s, zox_id(PinAside), m.aside);
    m.both = !limb->side && m.aside[0] > 0;
    for (int i = 0; i < flesh_rings; i++) {
        // most of it in the middle: its ends stay near as thin as the joints they're at
        const float swell = more * (0.3f + 0.7f * sinf(M_PI * i / (flesh_rings - 1)));
        m.width[i] = fmaxf(m.width[i] * measure + swell, model_limb_thinnest);
        m.depth[i] = fmaxf(m.depth[i] * deep + swell, model_limb_thinnest);
        m.push[i] *= deep;
        m.aside[i] *= measure;
        m.widest = fmaxf(m.widest, (fmaxf(m.width[i], m.depth[i]) * 1.15f + fabsf(m.aside[i]) + fabsf(m.push[i])) * (1 + 0.42f * m.square));
    }
    m.joint = (m.width[0] + m.blend) * (limb->side ? 1 : 1.6f);     // a trunk goes into itself all over
    return m;
}

static void model_flesh_step(ecs* world, const StackRun* s, entity vox) {
    const byte part = model_byte_input(s, zox_id(PinBone));
    const ModelBody* body = zox_get(vox, ModelBody);
    ModelLimbs* limbs = zox_getm(vox, ModelLimbs);
    ModelFleshes* fleshes = zox_getm(vox, ModelFleshes);
    for (int i = 0; i < limbs->length; i++) {
        if (limbs->value[i].part == part) {
            const ModelFlesh flesh = model_flesh_on(s, body, limbs, i);
            flesh_add(fleshes, &flesh);
            if (!limbs->value[i].width) {
                limbs->value[i].width = flesh.width[0];
                limbs->value[i].radius = (float2) { flesh.width[0], flesh.width[flesh_rings - 1] };
            }
        }
    }
}


// what a strand's places are of, in heads: as a mass's, but a chest's of its ribs' own width and a waist's of its share of that, its shoulders are as far out as their collarbones go
static float strand_measure(const ModelBody* body, const ModelLimb* limb) {
    return body->head * (limb->part == body_chest ? body->ribs : limb->part == body_waist ? body->ribs * body->waist : flesh_measure(body, limb));
}

static inline byte strand_arm(byte part) {
    return part == body_upper_arm || part == body_forearm || part == body_hand;
}

static inline byte strand_leg(byte part) {
    return part == body_thigh || part == body_shin || part == body_foot;
}

static int strand_limb(const ModelLimbs* limbs, byte part, sbyte side) {
    for (int i = 0; i < limbs->length; i++) {
        if (limbs->value[i].part == part && (!limbs->value[i].side || limbs->value[i].side == side)) {
            return i;
        }
    }
    return -1;
}

typedef struct {
    ModelFlesh ways;            // its bone's
    float measure;
    sbyte side;                 // a middle bone's other side is its twin's
} StrandEnd;

static StrandEnd strand_end(const ModelBody* body, const ModelLimbs* limbs, int bone, sbyte side) {
    const ModelLimb* limb = &limbs->value[bone];
    return (StrandEnd) { flesh_along(limb, bone), strand_measure(body, limb), limb->side ? 1 : side };
}

static float3 strand_place(const StrandEnd* e, float at, float aside, float push) {
    return float3_add(float3_add(float3_add(e->ways.from, float3_scale(e->ways.along, at * e->ways.length)), float3_scale(e->ways.across, aside * e->side * e->measure)),
        float3_scale(e->ways.front, push * e->measure));
}

static byte limb_under(const ModelLimbs* limbs, int limb, int of) {
    while (limb >= 0 && limb != of) {
        limb = limbs->value[limb].parent;
    }
    return limb == of;
}

// the bone p is by, of those from one to another: a muscle from the hips to a shin is by the thigh on its way, and
//  by the bone it ends on no further along that than it goes
static int strand_bone(const ModelLimbs* limbs, int from, int to, float until, float3 p) {
    int bone = from, both = 0;
    float least = 1e6f;
    for (int i = 0; i < limbs->length; i++) {
        both = limb_under(limbs, from, i) && limb_under(limbs, to, i) ? i : both;       // the last one they're both under
    }
    for (int i = both; i < limbs->length; i++) {
        if (i != both && limb_under(limbs, from, i) == limb_under(limbs, to, i)) {
            continue;
        }
        const float3 line = float3_sub(limbs->value[i].to, limbs->value[i].from), off = float3_sub(p, limbs->value[i].from);
        const float along = float3_dot(off, line) / fmaxf(0.0001f, float3_dot(line, line));
        if (i == to && from != to && along > until + 0.1f) {
            continue;
        }
        const float away = float3_length(float3_sub(off, float3_scale(line, clampf(along, 0, 1)))) * (limbs->value[i].side ? 1 : 0.6f);      // a trunk is thick
        bone = away < least ? i : bone;
        least = fminf(least, away);
    }
    return bone;
}


#define strand_wider 0.2f         // how much a full muscle adds to its width, and to its depth
#define strand_deeper 0.7f

// how thick a pad or a stroke is on this body
static float flesh_amount(const StackRun* s, const ModelBody* body) {
    return body->head * body->frame * (limb_pin(s, zox_id(PinAmount)) + body->bust * limb_pin(s, zox_id(PinBust))) + flesh_more(s, body);
}

// by the ways and measures strands go by. A smooth place is one that isn't on the body: as thick as its skin settles more
static void model_pad_step(ecs* world, const StackRun* s, entity vox) {
    const byte part = model_byte_input(s, zox_id(PinBone));
    const ModelBody* body = zox_get(vox, ModelBody);
    const ModelLimbs* limbs = zox_get(vox, ModelLimbs);
    const byte smooth = zox_has(s->step->node, ModelSmoothNode);
    const float size = body->head * body->frame, thick = smooth ? limb_pin(s, zox_id(PinAmount)) : flesh_amount(s, body);
    for (int i = 0; i < limbs->length && fabsf(thick) > 0.05f; i++) {
        const ModelLimb* limb = &limbs->value[i];
        if (limb->part == part) {
            const ModelFlesh ways = flesh_along(limb, i);
            const float measure = strand_measure(body, limb), aside = limb_pin(s, zox_id(PinAside)) * measure;
            const ModelPad pad = { .bone = i, .middle = float3_add(float3_add(ways.from, float3_scale(ways.along, limb_pin(s, zox_id(PinStart)) * ways.length)),
                float3_scale(ways.front, limb_pin(s, zox_id(PinPush)) * measure)), .along = ways.along, .across = ways.across, .aside = aside,
                .size = { fmaxf(1, limb_pin(s, zox_id(PinWidth)) * size), fmaxf(1, limb_pin(s, zox_id(PinHeight)) * size) }, .thick = thick,
                .hang = limb_pin(s, zox_id(PinHang)), .firm = limb_pin(s, zox_id(PinFirm)) * clampf(1.15f - body->fat, 0, 1), .both = !limb->side && aside > 0,
                .group = model_byte_input(s, zox_id(PinGroup)) };
            if (smooth) {
                add_to_ModelSmooths(zox_getm(vox, ModelSmooths), pad);
            } else {
                add_to_ModelPads(zox_getm(vox, ModelPads), pad);
            }
        }
    }
}

// what a feature makes of a place on its bone, and of a size
static void feature_place(const ModelFeature* feature, float* at, float* aside, float* push) {
    const float up = *at, out = *aside;
    *at = feature->at + (up * feature->high + out * feature->tilt) * feature->size;
    *aside = feature->aside + out * feature->wide * feature->size;
    *push = feature->push + (*push - up * feature->lean) * feature->size;
}

static void model_feature_step(ecs* world, const StackRun* s, entity vox) {
    zox_getm(vox, ModelBody)->feature = (ModelFeature) { model_byte_input(s, zox_id(PinBone)), limb_pin(s, zox_id(PinStart)), limb_pin(s, zox_id(PinAside)),
        limb_pin(s, zox_id(PinPush)), limb_pin(s, zox_id(PinRadius)), limb_pin(s, zox_id(PinWidth)), limb_pin(s, zox_id(PinHeight)), limb_pin(s, zox_id(PinTilt)),
        limb_pin(s, zox_id(PinLean)) };
}

// a strand on each side, one if it's all in the middle. A stroke is one on the skin: as high as a pad is thick, nothing at its ends
static void model_strand_step(ecs* world, const StackRun* s, entity vox) {
    const ModelBody* body = zox_get(vox, ModelBody);
    const ModelLimbs* limbs = zox_get(vox, ModelLimbs);
    const byte stroke = zox_has(s->step->node, ModelStrokeNode);
    ModelStrands* strands = zox_getm(vox, ModelStrands);
    ModelStrokes* strokes = zox_getm(vox, ModelStrokes);
    const float high = stroke ? flesh_amount(s, body) : 0;
    const byte on = model_byte_input(s, zox_id(PinBone)), onto = model_byte_input(s, zox_id(PinOnto)), beads = model_byte_input(s, zox_id(PinBeads));
    float at[2], aside[2], push[2], bow[3], width[flesh_rings], jaw[2], jaw_at[2], jaw_push[2], hips_at[2], ends[2];
    strand_pins(s, zox_id(PinStart), at, 2);
    strand_pins(s, zox_id(PinAside), aside, 2);
    strand_pins(s, zox_id(PinPush), push, 2);
    strand_pins(s, zox_id(PinBow), bow, 3);
    strand_pins(s, zox_id(PinJaw), jaw, 2);
    strand_pins(s, zox_id(PinJawAt), jaw_at, 2);
    strand_pins(s, zox_id(PinJawPush), jaw_push, 2);
    strand_pins(s, zox_id(PinHipsAt), hips_at, 2);
    strand_pins(s, zox_id(PinEnds), ends, 2);
    const int widths = flesh_pins(s, zox_id(PinWidth), width, flesh_rings);
    const ModelFeature* feature = body->feature.part == on ? &body->feature : NULL;
    for (byte i = 0; i < 2 && feature; i++) {
        feature_place(feature, &at[i], &aside[i], &push[i]);
    }
    for (byte i = 0; i < 3 && feature; i++) {
        bow[i] *= feature->size;
    }
    for (byte i = 0; i < 2; i++) {
        aside[i] += (aside[i] < 0 ? -1 : 1) * body->jaw * jaw[i];
        at[i] += body->jaw * jaw_at[i] + body->hips_tall * hips_at[i];
        push[i] += body->jaw * jaw_push[i];
    }
    // a bone's beads are its own, a muscle's show as it grows
    // strong is not swollen: it gets deeper with what it has, and only a little wider
    const float muscle = stroke ? 0 : body->muscle * float_lerp(limb_pin(s, zox_id(PinMuscle)), limb_pin(s, zox_id(PinMuscleHigh)), body->muscle_high);
    const byte color = model_byte_input(s, zox_id(PinA)), shade = model_byte_input(s, zox_id(PinB)), tendon = model_byte_input(s, zox_id(PinC));
    const float part = strand_arm(on) || strand_arm(onto) ? body->arm_frame : strand_leg(on) || strand_leg(onto) ? body->leg_frame : 1;
    const float size = body->head * body->frame * part * (1 + body->jaw * limb_pin(s, zox_id(PinJawWidth))) * (1 + strand_wider * muscle) * (feature ? feature->size : 1);
    const float flat = limb_pin(s, zox_id(PinFlat)) * (1 + strand_deeper * muscle) / (1 + strand_wider * muscle), blend = limb_pin(s, zox_id(PinBlend)) * body->head;
    const float swell = 0.38f * (tendon ? fminf(1, muscle) : 1);
    byte middle = !aside[0] && !aside[1] && !bow[0];
    for (sbyte side = 1; side >= -1 && widths; side -= 2) {
        const int bone = strand_limb(limbs, on, side), other = onto ? strand_limb(limbs, onto, side) : bone;
        if (bone < 0 || other < 0 || (side < 0 && middle && !limbs->value[bone].side && !limbs->value[other].side)) {
            continue;
        }
        const StrandEnd a = strand_end(body, limbs, bone, side), b = strand_end(body, limbs, other, side);
        const float3 start = strand_place(&a, at[0], aside[0], push[0]), end = strand_place(&b, at[1], aside[1], push[1]);
        const float3 out = float3_scale(float3_add(float3_add(float3_scale(a.ways.across, bow[0] * a.side), float3_scale(a.ways.front, bow[1])),
            float3_scale(a.ways.along, bow[2])), a.measure);
        const int pieces = stroke ? strand_pieces : beads ? beads * 4 : float3_length(out) > 0.02f * body->head ? strand_pieces : widths > 1 ? 4 : 1;
        const int number = stroke ? strokes->length : strands->length;
        ModelStrand piece = { .strand = number, .bone = bone, .blend = blend, .hole = model_byte_input(s, zox_id(PinHole)), .firm = limb_pin(s, zox_id(PinFirm)),
            .group = model_byte_input(s, zox_id(PinGroup)) };
        float3 before = start;
        float thick = 0;
        for (int i = 0; i <= pieces; i++) {
            const float t = (float) i / pieces;
            const float3 here = strand_point(start, end, out, t);
            const float r = fmaxf(model_limb_thinnest, strand_value(width, widths, t) * size * (beads ? 1 - swell * (1 - fabsf(sinf(M_PI * t * beads))) : 1));
            if (i) {
                // flat against what it lies on: out from its bone's line
                const float3 way = float3_normalize(float3_sub(here, before)), off = float3_sub(float3_scale(float3_add(here, before), 0.5f), a.ways.from);
                float3 face = float3_sub(off, float3_scale(a.ways.along, float3_dot(off, a.ways.along)));
                face = float3_sub(face, float3_scale(way, float3_dot(face, way)));
                face = float3_length(face) < 0.5f ? float3_sub(a.ways.front, float3_scale(way, float3_dot(a.ways.front, way))) : face;
                const float centre = t - 0.5f / pieces;
                const byte end = tendon && (centre < ends[0] || centre > 1 - ends[1]);
                piece.voxel = end ? tendon : color;
                piece.shade = end ? tendon : shade;
                piece.over = !color || end ? 0 : color == tendon ? fminf(strand_sheet * body->head, 0.5f * (thick + r) + strand_covers * body->head) : strand_covers * body->head;
                piece.bone = strand_bone(limbs, bone, other, at[1], float3_scale(float3_add(here, before), 0.5f));
                piece.from = before;
                piece.to = here;
                piece.out = float3_normalize(face);
                piece.width = (float2) { thick, r };
                piece.depth = (float2) { fmaxf(model_limb_thinnest, thick * flat), fmaxf(model_limb_thinnest, r * flat) };
                piece.high = (float2) { high * stroke_end(t - 1.0f / pieces), high * stroke_end(t) };
                if (stroke) {
                    add_to_ModelStrokes(strokes, piece);
                } else {
                    add_to_ModelStrands(strands, piece);
                }
            }
            before = here;
            thick = r;
        }
    }
}

static void model_cover_step(ecs* world, const StackRun* s, entity vox) {
    const byte part = model_byte_input(s, zox_id(PinBone));
    const ModelLimbs* limbs = zox_get(vox, ModelLimbs);
    ModelCovers* covers = zox_getm(vox, ModelCovers);
    for (int i = 0; i < limbs->length; i++) {
        if (limbs->value[i].part == part) {
            add_to_ModelCovers(covers, ((ModelCover) { i, limb_pin(s, zox_id(PinStart)), limb_pin(s, zox_id(PinFinish)), limb_pin(s, zox_id(PinDip)),
                model_byte_input(s, zox_id(PinA)), model_byte_input(s, zox_id(PinB)), model_byte_input(s, zox_id(PinC)) }));
        }
    }
}

static void model_mark_step(ecs* world, const StackRun* s, entity vox) {
    const byte part = model_byte_input(s, zox_id(PinBone));
    const ModelLimbs* limbs = zox_get(vox, ModelLimbs);
    ModelMarks* marks = zox_getm(vox, ModelMarks);
    const ModelFeature* feature = &zox_get(vox, ModelBody)->feature;
    ModelMark mark = { 0, limb_pin(s, zox_id(PinStart)), limb_pin(s, zox_id(PinAside)), limb_pin(s, zox_id(PinWidth)) * 0.5f, limb_pin(s, zox_id(PinHeight)) * 0.5f,
        limb_pin(s, zox_id(PinCurve)), limb_pin(s, zox_id(PinTilt)), model_byte_input(s, zox_id(PinA)), model_byte_input(s, zox_id(PinBoth)) };
    if (feature->part == part) {
        float push = 0;
        feature_place(feature, &mark.at, &mark.aside, &push);
        mark.width *= feature->size * feature->wide;
        mark.height *= feature->size * feature->high;
        mark.curve *= feature->size * feature->high;
        mark.tilt = mark.tilt * feature->size * feature->high + feature->tilt * mark.width;
    }
    for (int i = 0; i < limbs->length; i++) {
        if (limbs->value[i].part == part) {
            mark.bone = i;
            add_to_ModelMarks(marks, mark);
        }
    }
}

// whether another node of its kind comes after this one, in its graph or one that it's in: that one draws all this would and what's on it since
static byte node_later(ecs* world, const ModelRun* run, entity vox, entity kind) {
    const ModelRunLevels* levels = zox_get(vox, ModelRunLevels);
    ModelRunLevel level = { run->graph, run->step };
    for (int i = levels->length; i >= 0; i--) {
        const GraphStack* stack = graph_stack(world, level.graph);
        for (byte j = level.step; j < stack->count; j++) {
            const entity node = stack->steps[j].node;
            if (zox_has_id(node, kind) || node_graph_has(world, zox_get_link(world, node, NodeGraphLink), kind)) {
                return 1;
            }
        }
        level = i ? levels->value[i - 1] : level;
    }
    return 0;
}

// the next cube with something in it (run's part: 1 + where it looks from)
static void model_skin_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    if (!run->part && node_later(world, run, vox, zox_id(ModelSkinNode))) {
        return;
    }
    const LimbDraw draw = limb_draw_begin(world, run, vox);
    if (draw.depth < skin_cube_depth) {
        zox_loge("[skin] a body is at least depth %i", skin_cube_depth);
        return;
    }
    // its groups' colours after its own, once
    const byte groups = zox_has(vox, ModelGroupLook);
    if (groups && !run->part) {
        group_colors_add(zox_getm(vox, ColorRGBs));
    }
    const float head = zox_get(vox, ModelBody)->head;
    const byte cube_depth = skin_cube_depth + (draw.depth >= skin_cube_fine);
    SkinLook look = { .depth = cube_depth, .cube = 1 << cube_depth, .limbs = zox_get(vox, ModelLimbs), .fleshes = zox_get(vox, ModelFleshes), .strands = zox_get(vox, ModelStrands), .pads = zox_get(vox, ModelPads),
        .strokes = zox_get(vox, ModelStrokes), .smooths = zox_get(vox, ModelSmooths), .even = limb_pin(s, zox_id(PinEven)), .wrap = limb_pin(s, zox_id(PinWrap)), .keep = limb_pin(s, zox_id(PinKeep)),
        .crease = limb_pin(s, zox_id(PinCrease)) * head, .crease_wide = fmaxf(1, limb_pin(s, zox_id(PinCreaseWide)) * head),
        .covers = zox_get(vox, ModelCovers), .marks = zox_get(vox, ModelMarks), .head = head, .hem = fmaxf(1, 0.035f * head), .hollow = fmaxf(1.5f, 0.07f * head),
        .soft = (int) (limb_pin(s, zox_id(PinBlend)) * head + 0.5f), .thick = limb_pin(s, zox_id(PinAmount)) * head, .face = limb_pin(s, zox_id(PinFace)), .flat = limb_pin(s, zox_id(PinFlat)),
        .voxel = model_byte_input(s, zox_id(PinA)),
        .shade = model_byte_input(s, zox_id(PinB)), .fat = model_byte_input(s, zox_id(PinC)), .fat_shade = model_byte_input(s, zox_id(PinD)),
        .groups = groups ? zox_get(vox, ColorRGBs)->length - group_end * 2 + 1 : 0 };
    BodyParts parts;
    if (zox_has(vox, ModelPart)) {
        parts = create_body_parts(look.limbs);
        look.parts = &parts;
        look.only = body_part_find(&parts, zox_getv(vox, ModelPart));
    }
    // what's worked out round a cube goes by how wide a skin settles: a cube is 4 times as wide as that, or most of the work is there
    while (look.depth < int_min(skin_cube_most, draw.depth) && look.cube < 4 * skin_reach(&look)) {
        look.depth++;
        look.cube *= 2;
    }
    const int side = draw.length / look.cube, last = side * side * side;
    spinlock* lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(lock);
    int i = run->part ? run->part - 1 : 0;
    while (i < last && !skin_cube_draw(&draw, &look, (int3) { i % side, i / side % side, i / side / side })) {
        i++;
    }
    zox_octree_lock_end(lock);
    if (look.parts) {
        dispose_body_parts(&parts);
    }
    run->part = i < last ? i + 2 : 0;
}

// how far each place from a row's crown down past its ends is from what's drawn so far
static drape_field hair_field(const LimbDraw* draw, float3 centre, float head, float length) {
    const int side = head * (2.2f + length);
    drape_field f = { .from = { centre.x - side / 2, centre.y + head - side, centre.z - side / 2 }, .size = int3_single(side) };
    byte* in = calloc((size_t) side * side * side, 1);
    octree_fill_grid(*draw->voxels, 0, draw->depth, int3_zero, int3_scale(f.from, -1), in, side, 0);
    drape_field_make(&f, in);
    free(in);
    return f;
}

// a row of locks laid out, one piece together so it can hang: a body has few bones
static void hair_row_grow(ecs* world, const StackRun* s, entity vox, const LimbDraw* draw, int bone, int count) {
    ModelLimbs* limbs = zox_getm(vox, ModelLimbs);
    ModelLocks* locks = zox_getm(vox, ModelLocks);
    const ModelLimb root = limbs->value[bone];
    const float head = zox_get(vox, ModelBody)->head, high = limb_pin(s, zox_id(PinHigh)), fan = limb_pin(s, zox_id(PinFan)), vary = limb_pin(s, zox_id(PinVary));
    const float3 up = float3_normalize(float3_sub(root.to, root.from)), across = float3_normalize(float3_cross(up, (float3) { 0, 0, 1 })), front = float3_cross(across, up);
    const float3 centre = float3_add(root.from, float3_add(float3_scale(up, 0.56f * head), float3_scale(front, -0.05f * head)));
    HairLook look = { .apart = hair_field(draw, centre, head, limb_pin(s, zox_id(PinHang))), .centre = centre, .up = up, .front = front, .across = across, .head = head,
        .length = limb_pin(s, zox_id(PinHang)), .width = limb_pin(s, zox_id(PinWidth)), .thick = limb_pin(s, zox_id(PinRadius)), .curl = limb_pin(s, zox_id(PinCurl)),
        .lift = limb_pin(s, zox_id(PinLift)), .part = limb_pin(s, zox_id(PinPart)), .air = limb_pin(s, zox_id(PinAir)), .sweep = limb_pin(s, zox_id(PinSweep)), .spread = clampf(fan / 90, 0, 1) };
    float3 from = float3_zero, to = float3_zero;
    for (int i = 0; i < count; i++) {
        // across its fan, a little off its place, its length and way its own
        uint random = seed_stream((uint) zox_getv(vox, Seed) + (uint) model_byte_input(s, zox_id(PinSeed)) * 7919 + i * 104729, 0);     // the same on anyone, whatever ran before it
        const float t = count == 1 ? 0 : 2.0f * i / (count - 1) - 1, off = limb_vary(&random, 0, 0.35f / count);
        const float round = (model_byte_input(s, zox_id(PinOver)) ? 0 : 180) + limb_pin(s, zox_id(PinTurn)) + (t + off) * fan * 0.5f;
        const float own = clampf(1.6f * (t - limb_pin(s, zox_id(PinSide))), -1, 1) + limb_vary(&random, 0, 0.3f), size = limb_vary(&random, 1, 0.5f * vary);
        look.over = look.spread * (hair_over * high + hair_over_next * (i & 1));       // a tail is tied to its head, not laid over the rest
        ModelLock lock = hair_grow(&look, round, high, size, look.curl + limb_vary(&random, 0, 70 * vary), own);
        from = float3_add(from, float3_scale(lock.points[0], 1.0f / count));
        to = float3_add(to, float3_scale(lock.points[hair_points - 1], 1.0f / count));
        lock.tones = (byte3) { model_byte_input(s, zox_id(PinLight)), model_byte_input(s, zox_id(PinA)), model_byte_input(s, zox_id(PinShade)) };
        add_to_ModelLocks(locks, lock);
    }
    add_to_ModelLimbs(limbs, ((ModelLimb) { .pin = s->step->node, .parent = bone, .count = 1, .hangs = 1, .part = body_hair, .from = from, .to = to,
        .radius = { look.width * head * 0.5f, 0 }, .width = look.width * head * 0.5f }));
    for (int i = locks->length - count; i < locks->length; i++) {
        locks->value[i].bone = limb_bone_value(limbs, limbs->length - 1);
    }
    free(look.apart.apart);
}

// its row laid out first. The last row's node then draws them all, a cube with hair in it a step (run's part: 1 + the next)
static void model_hair_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    const LimbDraw draw = limb_draw_begin(world, run, vox);
    const ModelLimbs* limbs = zox_get(vox, ModelLimbs);
    const byte on = model_byte_input(s, zox_id(PinBone));
    int bone = 0;
    while (bone < limbs->length && limbs->value[bone].part != on) {
        bone++;
    }
    const int count = model_byte_input(s, zox_id(PinCount));
    if (bone == limbs->length || !count) {
        zox_loge("[hair] there's no bone [%i] for its [%i] locks", on, count);
        return;
    }
    if (!run->part) {
        hair_row_grow(world, s, vox, &draw, bone, count);
        run->part = !node_later(world, run, vox, zox_id(ModelHairNode));
        return;
    }
    const ModelLimb root = zox_get(vox, ModelLimbs)->value[bone];
    const float head = zox_get(vox, ModelBody)->head;
    const float3 up = float3_normalize(float3_sub(root.to, root.from)), centre = float3_add(root.from, float3_scale(up, 0.56f * head));
    const ModelLocks* locks = zox_get(vox, ModelLocks);
    HairNear* nearby = malloc((locks->length * (hair_points - 1) + 1) * sizeof(HairNear));
    const int side = int_max(1, draw.length / hair_cube), last = side * side * side;
    spinlock* lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(lock);
    int i = run->part - 1;
    byte any = 0;
    for (; i < last && !any; i++) {
        const int3 corner = { i % side * hair_cube, i / side % side * hair_cube, i / side / side * hair_cube };
        if (!hair_find(locks, float3_add(int3_to_float3(corner), float3_single(hair_cube * 0.5f)), hair_cube * 0.87f, nearby)) {
            continue;
        }
        for (int j = 0; j < hair_cube_blocks * hair_cube_blocks * hair_cube_blocks; j++) {
            const int3 block = { j % hair_cube_blocks, j / hair_cube_blocks % hair_cube_blocks, j / hair_cube_blocks / hair_cube_blocks };
            any |= hair_block_draw(&draw, locks, centre, up, head, int3_add(corner, int3_scale(block, hair_block)), nearby);
        }
    }
    zox_octree_lock_end(lock);
    free(nearby);
    run->part = i < last ? i + 1 : 0;
}

static byte flesh_node(ecs* world, entity node) {
    return zox_has(node, ModelSkeletonNode) || zox_has(node, ModelFleshNode) || zox_has(node, ModelPadNode) || zox_has(node, ModelSmoothNode) || zox_has(node, ModelStrandNode) || zox_has(node, ModelStrokeNode) || zox_has(node, ModelCoverNode) ||
        zox_has(node, ModelMarkNode) || zox_has(node, ModelFeatureNode) || zox_has(node, ModelSkinNode) || zox_has(node, ModelHairNode);
}

static void model_flesh_node_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    const entity node = s->step->node;
    if (!zox_has(vox, ModelBody) || !zox_has(vox, ModelLimbs)) {
        zox_loge("[%s] model [%s] has no bones, its graph needs a skeleton node", zox_get(node, ZoxName)->value, zox_getn(vox));
    } else if (zox_has(node, ModelSkeletonNode)) {
        model_skeleton_step(world, s, vox);
    } else if (zox_has(node, ModelFleshNode)) {
        model_flesh_step(world, s, vox);
    } else if (zox_has(node, ModelPadNode) || zox_has(node, ModelSmoothNode)) {
        model_pad_step(world, s, vox);
    } else if (zox_has(node, ModelStrandNode) || zox_has(node, ModelStrokeNode)) {
        model_strand_step(world, s, vox);
    } else if (zox_has(node, ModelCoverNode)) {
        model_cover_step(world, s, vox);
    } else if (zox_has(node, ModelMarkNode)) {
        model_mark_step(world, s, vox);
    } else if (zox_has(node, ModelFeatureNode)) {
        model_feature_step(world, s, vox);
    } else if (zox_has(node, ModelHairNode)) {
        model_hair_step(world, run, s, vox);
    } else {
        model_skin_step(world, run, s, vox);
    }
}
