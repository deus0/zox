// limb nodes' steps on their model: its pieces (ModelLimbs) and their voxels, each voxel's piece in BoneNode
//  - a limbs node grows its pieces at once, no voxels yet; they're then drawn a piece at a time, a clumps node's clumps one at
//    a time, so a frame's budget (sys/stack.c) is passed by one of them at most (ModelRun's part: which is next)
//  - one like another (LimbsLike) grows by that one's seed, its limbs past the first turned a little by its own
//  - its bones (CombineBones: a piece's bone) as its end step runs
#define model_limb_voxels_max 254       // BoneNode's a byte: pieces past it are their parent's voxels
#define model_limb_thinnest 0.87f       // half a voxel's diagonal: a limb thinner had gaps

static float limb_pin(const StackRun* s, entity role) {
    const float* value = stack_input(s, role, zox_id(FloatValue));
    return value ? *value : 0;
}

static float2 limb_range(const StackRun* s, entity role) {
    const float2* value = stack_input(s, role, zox_id(Float2Value));
    return value ? *value : float2_zero;
}

// the output its "source" is wired to, 0 if it isn't
static entity limb_source(ecs* world, const StackRun* s) {
    const entity source = stack_input_source(s, zox_id(PinSource));
    return source && zox_has(source, NodeOutput) ? source : 0;
}

// a range's value for this model
static inline float limb_pick(uint* random, float2 range) {
    return range.x + (range.y - range.x) * motif_unit(seed_next(random));
}

// a limb's own, up to more either way
static inline float limb_vary(uint* random, float value, float more) {
    return value + more * (2 * motif_unit(seed_next(random)) - 1);
}

// a model's limbs' seed: its own, or the one's it's like (LimbsLike)
static inline uint limbs_seed(ecs* world, entity vox) {
    return (uint) (zox_has(vox, LimbsLike) ? zox_getv(vox, LimbsLike) : zox_getv(vox, Seed));
}

// a model about to run a graph with limbs: what they write, its last run's cleared; 1 if it was added now
static byte model_limbs_begin(ecs* world, entity model, const GraphStack* stack) {
    byte limbs = 0;
    for (byte i = 0; i < stack->count && !limbs; i++) {
        limbs = zox_has(stack->steps[i].node, ModelLimbsNode) || zox_has(stack->steps[i].node, ModelBellNode);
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
    spinlock* lock = zox_octree_lock(world, model);
    zox_octree_lock_begin(lock);
    VoxelNode* voxels = zox_getm(model, VoxelNode);
    collapse_VoxelNode(voxels);
    octree_set_value(voxels, 0);
    BoneNode* bones = zox_getm(model, BoneNode);
    collapse_BoneNode(bones);
    octree_set_value(bones, 0);
    zox_octree_lock_end(lock);
    return 0;
}

static LimbDraw limb_draw_begin(ecs* world, const ModelRun* run, entity vox) {
    const byte depth = zox_getv(vox, NodeDepth);
    return (LimbDraw) { zox_getm(vox, VoxelNode), zox_getm(vox, BoneNode), depth, octree_size(depth), run->range,
        seed_stream((uint) zox_getv(vox, Seed), run->step) };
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
    float length, radius, tip, flare, rise, wander;
    entity pin;
    int parent;
    int pieces, bones;
    byte hangs;
} LimbGrow;

// its radius t along it: from its foot, flared, to its tip
static inline float limb_radius(float radius, float tip, float flare, float t) {
    return fmaxf(model_limb_thinnest, radius * (1 + (tip - 1) * t + flare * expf(-t * 12)));
}

// a limb grown a piece at a time, each turned a little from the last, its pieces added
static void limb_grow(ModelLimbs* limbs, uint* random, LimbGrow g) {
    const int count = int_max(1, g.pieces);
    for (int i = 0; i < count; i++) {
        const float3 wander = { limb_vary(random, 0, 1), limb_vary(random, 0, 0.5f), limb_vary(random, 0, 1) };
        if (i) {
            g.way = float3_normalize(float3_add(g.way, float3_add((float3) { 0, g.rise, 0 }, float3_scale(wander, g.wander))));
        }
        const float start = (float) i / count, end = (i + 1.0f) / count;
        ModelLimb limb = { .pin = g.pin, .parent = g.parent, .from = g.at, .width = g.radius, .along = start * g.length,
            .radius = { limb_radius(g.radius, g.tip, g.flare, start), limb_radius(g.radius, g.tip, g.flare, end) },
            .place = i, .count = count, .bone = i < g.bones, .hangs = g.hangs };
        limb.to = float3_add(g.at, float3_scale(g.way, g.length / count));
        limb.to.y = fmaxf(limb.to.y, 0);      // roots lie on the floor
        add_to_ModelLimbs(limbs, limb);
        g.parent = limbs->length - 1;
        g.at = limb.to;
    }
}

// a piece's voxels, drawn in parts a voxel wider at most: its limb's foot's flare is a curve
static void limb_piece_draw(const LimbDraw* draw, const ModelLimbs* limbs, int piece, float tip, float flare, float bark) {
    const ModelLimb* limb = &limbs->value[piece];
    const float start = (float) limb->place / limb->count, length = float3_length(float3_sub(limb->to, limb->from)) * limb->count;
    const int parts = int_max(1, (int) ceilf(limb->radius.x - limb->radius.y));
    for (int j = 0; j < parts; j++) {
        const float a = (float) j / parts, b = (j + 1.0f) / parts, t = start + a / limb->count;
        const float2 radius = { limb_radius(limb->width, tip, flare, t), limb_radius(limb->width, tip, flare, start + b / limb->count) };
        limb_draw(draw, float3_lerp(limb->from, limb->to, a), float3_lerp(limb->from, limb->to, b), radius,
            fminf(bark, radius.x * 0.3f), limb->along + a * length / limb->count, limb_bone_value(limbs, piece));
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

// a limbs node's pieces, on each of its source's limbs
static void model_limbs_grow(ecs* world, const ModelRun* run, const StackRun* s, entity vox, entity pin) {
    uint random = seed_stream(limbs_seed(world, vox), run->step), own = seed_stream((uint) zox_getv(vox, Seed), run->step);
    const float unlike = zox_has(vox, LimbsLike) ? model_limb_unlike : 0;
    ModelLimbs* limbs = zox_getm(vox, ModelLimbs);
    const int side = octree_size(zox_getv(vox, NodeDepth));
    const float2 length = limb_range(s, zox_id(PinLength)), spread = limb_range(s, zox_id(PinSpread));
    const float2 from = limb_range(s, zox_id(PinLimbFrom)), count = limb_range(s, zox_id(PinCount));
    const float width = limb_pin(s, zox_id(PinLimbRadius)), spread_vary = limb_pin(s, zox_id(PinSpreadVary));
    const float count_vary = limb_pin(s, zox_id(PinCountVary)), length_vary = limb_pin(s, zox_id(PinLengthVary));
    const float each_length = limb_pick(&random, length), each_spread = limb_pick(&random, spread);
    const float shorter = limb_pin(s, zox_id(PinShorter)) * motif_unit(seed_next(&random));
    const float ring = limb_pin(s, zox_id(PinLimbRing));
    const entity source = limb_source(world, s);
    LimbGrow g = { .tip = limb_pin(s, zox_id(PinLimbTip)), .flare = limb_pin(s, zox_id(PinLimbFlare)),
        .rise = limb_pin(s, zox_id(PinLimbRise)), .wander = limb_pin(s, zox_id(PinLimbWander)), .pin = pin,
        .pieces = model_byte_input(s, zox_id(PinLimbPieces)), .bones = model_byte_input(s, zox_id(PinLimbBones)), .hangs = ring > 0 };
    if (!source) {
        g.at = (float3) { side * 0.5f, 0, side * 0.5f };
        g.way = limb_way((float3) { 0, 1, 0 }, limb_vary(&random, each_spread, spread_vary), M_PI * 2 * motif_unit(seed_next(&random)));
        g.length = each_length * side;
        g.radius = width * side;
        g.parent = -1;
        limb_grow(limbs, &random, g);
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
        const int grown = (int) roundf(limb_vary(&random, limb_pick(&random, count), count_vary));
        const float turned = M_PI * 2 * motif_unit(seed_next(&random));
        for (int j = 0; j < grown; j++) {
            const float along = (j + 0.15f + 0.7f * motif_unit(seed_next(&random))) / grown;
            float3 way;
            float radius;
            g.at = limb_at(limbs, i, from.x + (from.y - from.x) * along, &g.parent, &way, &radius);
            // the golden angle round it, so no two are over each other
            g.way = limb_way(way, limb_vary(&random, each_spread, spread_vary), limb_vary(&random, turned + j * 2.3999632f, 0.35f));
            if (ring > 0) {
                // evenly round it, off the other way from its parent's
                const float turn = turned + (j + 0.3f * motif_unit(seed_next(&random))) * M_PI * 2 / grown;
                way = float3_scale(way, -1);
                g.at = float3_add(g.at, float3_scale(limb_way(way, 90, turn), ring * radius));
                g.way = limb_way(way, limb_vary(&random, each_spread, spread_vary), turn);
            }
            if (unlike) {
                g.way = limb_way(g.way, limb_vary(&own, 0, unlike), M_PI * 2 * motif_unit(seed_next(&own)));
            }
            g.length = parent_length * fmaxf(0.05f, limb_vary(&random, each_length, length_vary)) * (1 - shorter * along);
            g.radius = width * radius;
            limb_grow(limbs, &random, g);
        }
    }
}

// a clump at a limb's end, its own seed the piece's place
static void model_clump_grow(const StackRun* s, const LimbDraw* draw, const ModelLimbs* limbs, int piece) {
    uint random = seed_stream(draw->salt, piece);
    const float2 size = limb_range(s, zox_id(PinSize));
    const float radius = limb_pick(&random, size) * draw->length;
    const float3 around = { radius * limb_vary(&random, 1, 0.15f), radius * limb_pin(s, zox_id(PinClumpHeight)), radius * limb_vary(&random, 1, 0.15f) };
    const LimbClump clump = { limbs->value[piece].to, around, limb_pin(s, zox_id(PinRough)), seed_next(&random) };
    clump_draw(draw, &clump, limb_vary(&random, 0, 0.12f), limb_bone_value(limbs, piece));
}

// a bell node's one piece, from its middle up to its top, and its voxels
static void model_bell_grow(ecs* world, const ModelRun* run, const StackRun* s, entity vox) {
    uint random = seed_stream(limbs_seed(world, vox), run->step);
    ModelLimbs* limbs = zox_getm(vox, ModelLimbs);
    const LimbDraw draw = limb_draw_begin(world, run, vox);
    LimbBell bell = { .centre = float3_single(draw.length * 0.5f), .radius = limb_pick(&random, limb_range(s, zox_id(PinSize))) * draw.length,
        .lobes = roundf(limb_pick(&random, limb_range(s, zox_id(PinCount)))), .rough = limb_pin(s, zox_id(PinRough)),
        .rim = limb_pin(s, zox_id(PinLimbTip)), .wall = limb_pin(s, zox_id(PinBellWall)), .turn = M_PI * 2 * motif_unit(seed_next(&random)) };
    bell.height = bell.radius * limb_vary(&random, limb_pin(s, zox_id(PinClumpHeight)), 0.12f);
    bell.skirt = bell.radius * limb_vary(&random, limb_pin(s, zox_id(PinBellSkirt)), 0.08f);
    add_to_ModelLimbs(limbs, ((ModelLimb) { .pin = find_node_pin(world, s->step->node, zox_id(NodeOutput), zox_id(PinLimbs)),
        .parent = -1, .from = bell.centre, .to = float3_add(bell.centre, (float3) { 0, bell.height, 0 }),
        .radius = { bell.radius, bell.radius }, .count = 1, .width = bell.radius, .bone = 1, .bell = 1 }));
    spinlock* lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(lock);
    bell_draw(&draw, &bell, limb_bone_value(limbs, limbs->length - 1));
    zox_octree_lock_end(lock);
}

static byte limb_node(ecs* world, entity node) {
    return zox_has(node, ModelLimbsNode) || zox_has(node, ModelClumpsNode) || zox_has(node, ModelBellNode);
}

// one part of a limbs or clumps node: its pieces grown, or the next of them drawn (run's part: 1 + where it looks from)
static void model_limbs_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    if (!zox_has(vox, ModelLimbs) || !zox_has(vox, VoxelNode)) {
        zox_loge("[limbs] model [%s] has no limbs to grow, its graph needs a limbs node", zox_getn(vox));
        return;
    }
    if (zox_has(s->step->node, ModelBellNode)) {
        model_bell_grow(world, run, s, vox);
        return;
    }
    const byte clumps = zox_has(s->step->node, ModelClumpsNode);
    const entity pin = clumps ? limb_source(world, s) : find_node_pin(world, s->step->node, zox_id(NodeOutput), zox_id(PinLimbs));
    if (!clumps && !run->part) {
        model_limbs_grow(world, run, s, vox, pin);
    }
    const ModelLimbs* limbs = zox_get(vox, ModelLimbs);
    int piece = run->part ? run->part - 1 : 0;
    while (piece < limbs->length && (!pin || limbs->value[piece].pin != pin ||
        (clumps && limbs->value[piece].place + 1 != limbs->value[piece].count)))
    {
        piece++;
    }
    run->part = 0;
    if (piece >= limbs->length) {
        return;
    }
    const LimbDraw draw = limb_draw_begin(world, run, vox);
    spinlock* lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(lock);
    if (clumps) {
        model_clump_grow(s, &draw, limbs, piece);
    } else {
        limb_piece_draw(&draw, limbs, piece, limb_pin(s, zox_id(PinLimbTip)), limb_pin(s, zox_id(PinLimbFlare)),
            limb_pin(s, zox_id(PinLimbBark)));
    }
    zox_octree_lock_end(lock);
    run->part = piece + 2;
}

// a grown model done: BoneNode's voxels small as its own, each piece's bone, in the pieces' order; its own if it's one
//  and there's room (zox_bones_max), else its parent's. The first is always a bone
static void model_limbs_end(ecs* world, entity vox) {
    if (!zox_has(vox, ModelLimbs)) {
        return;
    }
    spinlock* lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(lock);
    optimize_reduce_BoneNode(zox_getm(vox, BoneNode));
    zox_octree_lock_end(lock);
    const ModelLimbs* limbs = zox_get(vox, ModelLimbs);
    // a bell's body is its bell, as big round its middle, not what hangs from it: a character's box is this (bones/sys/bounds.c)
    if (limbs->length && limbs->value[0].bell) {
        const ModelLimb* bell = &limbs->value[0];
        zox_setv(vox, FleshSize, ((int3) { 2 * bell->radius.x, 2 * (bell->to.y - bell->from.y), 2 * bell->radius.x }));
    }
    CombineBones* bones = zox_getm(vox, CombineBones);
    resize_CombineBones(bones, limbs->length);
    int count = 0;
    for (int i = 0; i < limbs->length; i++) {
        const ModelLimb* limb = &limbs->value[i];
        bones->value[i] = limb->parent < 0 || (limb->bone && count < zox_bones_max) ? count++ : bones->value[limb->parent];
    }
}
