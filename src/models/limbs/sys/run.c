// limb nodes' steps on their model: its pieces (ModelLimbs) and their voxels, each voxel's piece in BoneNode
//  - its bones (CombineBones: a piece's bone) as its end step runs
#define model_limb_voxels_max 254       // BoneNode's a byte: pieces past it are their parent's voxels
#define model_limb_thinnest 0.87f       // half a voxel's diagonal: a limb thinner had gaps

static float3 limb_pin(const StackRun* s, entity role) {
    const float3* value = stack_input(s, role, zox_id(Float3Value));
    return value ? *value : float3_zero;
}

// the output its "source" is wired to, 0 if it isn't
static entity limb_source(ecs* world, const StackRun* s) {
    const entity source = stack_input_source(s, zox_id(PinSource));
    return source && zox_has(source, NodeOutput) ? source : 0;
}

// a range's value for this model
static inline float limb_pick(uint* random, float3 range) {
    return range.x + (range.y - range.x) * motif_unit(seed_next(random));
}

// a limb's own, up to more either way
static inline float limb_vary(uint* random, float value, float more) {
    return value + more * (2 * motif_unit(seed_next(random)) - 1);
}

// a model about to run a graph with limbs: what they write, its last run's cleared; 1 if it was added now
static byte model_limbs_begin(ecs* world, entity model, const GraphStack* stack) {
    byte limbs = 0;
    for (byte i = 0; i < stack->count && !limbs; i++) {
        limbs = zox_has(stack->steps[i].node, ModelLimbsNode);
    }
    if (!limbs) {
        return 0;
    }
    if (!zox_has(model, ModelLimbs)) {
        zox_add(model, ModelLimbs);
        zox_add(model, CombineBones);
        zox_setv(model, BoneNode, 0);
        return 1;
    }
    resize_ModelLimbs(zox_getm(model, ModelLimbs), 0);
    VoxelNode* voxels = zox_getm(model, VoxelNode);
    close_VoxelNode(voxels);
    voxels->value = 0;
    BoneNode* bones = zox_getm(model, BoneNode);
    close_BoneNode(bones);
    bones->value = 0;
    return 0;
}

static LimbDraw limb_draw_begin(ecs* world, const ModelRun* run, entity vox, uint salt) {
    const byte depth = zox_getv(vox, NodeDepth);
    return (LimbDraw) { zox_getm(vox, VoxelNode), zox_getm(vox, BoneNode), depth, octree_size(depth), run->range, salt };
}

// a piece's place in BoneNode, its nearest parent's that has one past the byte
static byte limb_bone_value(const ModelLimbs* limbs, int piece) {
    while (piece >= model_limb_voxels_max) {
        piece = limbs->value[piece].parent;
    }
    return piece + 1;
}

// where a limb (its first piece) is t along it: the piece it's in, its way and its radius there
static float3 limb_at(const ModelLimbs* limbs, int first, float t, int* piece, float3* way, float* radius) {
    const int count = limbs->value[first].count, k = int_min(count - 1, (int) (t * count));
    const ModelLimb* limb = &limbs->value[first + k];
    const float part = t * count - k;
    *piece = first + k;
    *way = float3_normalize(float3_sub(limb->to, limb->from));
    *radius = limb->radius.x + (limb->radius.y - limb->radius.x) * part;
    return float3_lerp(limb->from, limb->to, part);
}

typedef struct {
    float3 at, way;
    float length, radius, tip, flare, rise, wander, bark;
    entity pin;
    int parent;
    byte3 pieces;
} LimbGrow;

// its radius t along it: from its foot, flared, to its tip
static inline float limb_radius(const LimbGrow* g, float t) {
    return fmaxf(model_limb_thinnest, g->radius * (1 + (g->tip - 1) * t + g->flare * expf(-t * 12)));
}

// a limb grown a piece at a time, each turned a little from the last, its pieces added
static void limb_grow(ModelLimbs* limbs, const LimbDraw* draw, uint* random, LimbGrow g) {
    const int count = int_max(1, g.pieces.x);
    for (int i = 0; i < count; i++) {
        const float3 wander = { limb_vary(random, 0, 1), limb_vary(random, 0, 0.5f), limb_vary(random, 0, 1) };
        if (i) {
            g.way = float3_normalize(float3_add(g.way, float3_add((float3) { 0, g.rise, 0 }, float3_scale(wander, g.wander))));
        }
        const float start = (float) i / count, end = (i + 1.0f) / count;
        ModelLimb limb = { .pin = g.pin, .parent = g.parent, .from = g.at, .radius = { limb_radius(&g, start), limb_radius(&g, end) },
            .place = i, .count = count, .bone = i < g.pieces.y };
        limb.to = float3_add(g.at, float3_scale(g.way, g.length / count));
        limb.to.y = fmaxf(limb.to.y, 0);      // roots lie on the floor
        add_to_ModelLimbs(limbs, limb);
        g.parent = limbs->length - 1;
        // drawn in parts a voxel wider at most: its foot's flare is a curve
        const int parts = int_max(1, (int) ceilf(limb.radius.x - limb.radius.y));
        for (int j = 0; j < parts; j++) {
            const float a = (float) j / parts, b = (j + 1.0f) / parts, t = start + a / count;
            const float2 radius = { limb_radius(&g, t), limb_radius(&g, start + b / count) };
            limb_draw(draw, float3_lerp(limb.from, limb.to, a), float3_lerp(limb.from, limb.to, b), radius,
                fminf(g.bark, radius.x * 0.3f), t * g.length, limb_bone_value(limbs, g.parent));
        }
        g.at = limb.to;
    }
}

// a limb's way off its parent's: spread degrees off it, turned round it by turn (radians)
static float3 limb_way(float3 parent, float spread, float turn) {
    const float3 side = float3_normalize(float3_cross(parent, fabsf(parent.y) < 0.9f ? (float3) { 0, 1, 0 } : (float3) { 1, 0, 0 }));
    const float3 other = float3_cross(parent, side);
    const float3 out = float3_add(float3_scale(side, cosf(turn)), float3_scale(other, sinf(turn)));
    const float angle = spread * degreesToRadians;
    return float3_normalize(float3_add(float3_scale(parent, cosf(angle)), float3_scale(out, sinf(angle))));
}

static void model_limbs_grow(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    uint random = seed_stream((uint) zox_getv(vox, Seed), run->step);
    ModelLimbs* limbs = zox_getm(vox, ModelLimbs);
    const LimbDraw draw = limb_draw_begin(world, run, vox, seed_next(&random));
    const float3 length = limb_pin(s, zox_id(PinLimbLength)), width = limb_pin(s, zox_id(PinLimbWidth));
    const float3 from = limb_pin(s, zox_id(PinLimbFrom)), spread = limb_pin(s, zox_id(PinLimbSpread));
    const float3 curve = limb_pin(s, zox_id(PinLimbCurve)), count = limb_pin(s, zox_id(PinCount));
    const byte3* pieces = stack_input(s, zox_id(PinLimbPieces), zox_id(Byte3Value));
    const float each_length = limb_pick(&random, length), each_spread = limb_pick(&random, spread);
    const float shorter = from.z * motif_unit(seed_next(&random));
    const entity source = limb_source(world, s);
    LimbGrow g = { .tip = width.y, .flare = width.z, .rise = curve.x, .wander = curve.y, .bark = curve.z,
        .pin = find_node_pin(world, s->step->node, zox_id(NodeOutput), zox_id(PinLimbs)), .pieces = pieces ? *pieces : (byte3) { 1 } };
    if (!source) {
        g.at = (float3) { draw.length * 0.5f, 0, draw.length * 0.5f };
        g.way = limb_way((float3) { 0, 1, 0 }, limb_vary(&random, each_spread, spread.z), 6.2831853f * motif_unit(seed_next(&random)));
        g.length = each_length * draw.length;
        g.radius = width.x * draw.length;
        g.parent = -1;
        limb_grow(limbs, &draw, &random, g);
        return;
    }
    const int parents = limbs->length;
    for (int i = 0; i < parents; i++) {
        if (limbs->value[i].pin != source || limbs->value[i].place) {
            continue;
        }
        float parent_length = 0;
        for (int j = 0; j < limbs->value[i].count; j++) {
            parent_length += float3_length(float3_sub(limbs->value[i + j].to, limbs->value[i + j].from));
        }
        const int grown = (int) roundf(limb_vary(&random, limb_pick(&random, count), count.z));
        const float turned = 6.2831853f * motif_unit(seed_next(&random));
        for (int j = 0; j < grown; j++) {
            const float along = (j + 0.15f + 0.7f * motif_unit(seed_next(&random))) / grown;
            float3 way;
            float radius;
            g.at = limb_at(limbs, i, from.x + (from.y - from.x) * along, &g.parent, &way, &radius);
            // the golden angle round it, so no two are over each other
            g.way = limb_way(way, limb_vary(&random, each_spread, spread.z), limb_vary(&random, turned + j * 2.3999632f, 0.35f));
            g.length = parent_length * fmaxf(0.05f, limb_vary(&random, each_length, length.z)) * (1 - shorter * along);
            g.radius = width.x * radius;
            limb_grow(limbs, &draw, &random, g);
        }
    }
}

static void model_clumps_grow(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    uint random = seed_stream((uint) zox_getv(vox, Seed), run->step);
    const ModelLimbs* limbs = zox_get(vox, ModelLimbs);
    const LimbDraw draw = limb_draw_begin(world, run, vox, seed_next(&random));
    const float3 size = limb_pin(s, zox_id(PinSize)), rough = limb_pin(s, zox_id(PinRough));
    const entity source = limb_source(world, s);
    for (int i = 0; source && i < limbs->length; i++) {
        const ModelLimb* limb = &limbs->value[i];
        if (limb->pin != source || limb->place + 1 != limb->count) {
            continue;
        }
        const float radius = limb_pick(&random, size) * draw.length;
        const float3 around = { radius * limb_vary(&random, 1, 0.15f), radius * rough.y, radius * limb_vary(&random, 1, 0.15f) };
        const LimbClump clump = { limb->to, around, rough.x, seed_next(&random) };
        clump_draw(&draw, &clump, limb_vary(&random, 0, 0.12f), limb_bone_value(limbs, i));
    }
}

static byte limb_node(ecs* world, entity node) {
    return zox_has(node, ModelLimbsNode) || zox_has(node, ModelClumpsNode);
}

static void model_limbs_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    if (!zox_has(vox, ModelLimbs) || !zox_has(vox, VoxelNode)) {
        zox_loge("[limbs] model [%s] has no limbs to grow, its graph needs a limbs node", zox_getn(vox));
        return;
    }
    spinlock* lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(lock);
    if (zox_has(s->step->node, ModelLimbsNode)) {
        model_limbs_grow(world, run, s, vox);
    } else {
        model_clumps_grow(world, run, s, vox);
    }
    zox_octree_lock_end(lock);
}

// a grown model done: BoneNode's voxels small as its own, each piece's bone, in the pieces' order; its own if it's one
//  and there's room (zox_bones_max), else its parent's. The first is always a bone
static void model_limbs_end(ecs* world, entity vox) {
    if (!zox_has(vox, ModelLimbs)) {
        return;
    }
    optimize_reduce_BoneNode(zox_getm(vox, BoneNode));
    const ModelLimbs* limbs = zox_get(vox, ModelLimbs);
    CombineBones* bones = zox_getm(vox, CombineBones);
    resize_CombineBones(bones, limbs->length);
    int count = 0;
    for (int i = 0; i < limbs->length; i++) {
        const ModelLimb* limb = &limbs->value[i];
        bones->value[i] = limb->parent < 0 || (limb->bone && count < zox_bones_max) ? count++ : bones->value[limb->parent];
    }
}
