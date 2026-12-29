// manual test: genes_walk, bodies grown from genes walk and keep their balance, at both ends of every gene
//  - each gene of a kind's list at its least and at its most, then three bodies with every gene anywhere, by a fixed seed. Each is
//    built as any character is, of boxes (box_body.c), and its joints' places at rest read off its bones
//  - a gene that moves no joint is left out, so one that comes to is in this by itself, and as many legs as the body has
//  - then bare skeletons with those joints go through what bones' own bodies do: the course of locomotion, the limits of leg_joints,
//    the shoves of balance_shoved. A foot reaches the ground and stays put, no joint's past its limits, it gets as far as it's
//    asked to, a hit doesn't knock it over
//  - the genes are the running game's (--game), else height and arms by themselves
//  - run: bash bsh/tst.sh genes_walk --game zoxel
#define zox_tst_gw_mixed 3
#define zox_tst_gw_tries zox_tst_loco_most
static Genes zox_tst_gw_genes;
static zox_tst_loco_kind zox_tst_gw_kinds[zox_tst_gw_tries];
static char zox_tst_gw_names[zox_tst_gw_tries][48];
static int zox_tst_gw_count, zox_tst_gw_tried;

// the longest list of the game's kinds, else one here
static void zox_tst_gw_list(ecs* world) {
    const Gene plain[] = {
        { "height", 1.4f, 2, 1.4f, 2, zox_id(HeightFloat), 0 },
        { "arms", 0.8f, 1.2f, 0.8f, 1.2f, zox_id(ArmReach), 0 }
    };
    const Gene* list = plain;
    int length = sizeof(plain) / sizeof(*plain);
    iter it = zox_each(world, Genes);
    while (zox_each_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const Genes* its = zox_get(it.entities[i], Genes);
            if (its && (list == plain || its->length > length)) {
                list = its->value;
                length = its->length;
            }
        }
    }
    zox_log("[tst] genes_walk: [%i] genes, %s", length, list == plain ? "its own" : "the game's");
    initialize_Genes(&zox_tst_gw_genes, length);
    memcpy(zox_tst_gw_genes.value, list, length * sizeof(Gene));
}

// the tried body's genes, its name with them: the middle of all, each at its least and its most, then all by a seed
static void zox_tst_gw_grow(ecs* world, entity character, int tried) {
    const int count = zox_tst_gw_genes.length, ends = 1 + 2 * count;
    char* name = zox_tst_gw_names[zox_tst_gw_count];
    Genome genome = { 0 };
    initialize_Genome(&genome, count);
    for (int i = 0; i < count; i++) {
        genome.value[i] = tried < ends ? 128 : (byte) seed_range((uint) seed_of(tried, zox_tst_gw_genes.value[i].name, 0), 0, 256);
    }
    if (!tried) {
        snprintf(name, sizeof(*zox_tst_gw_names), "middling");
    } else if (tried < ends) {
        const int i = (tried - 1) / 2;
        const byte most = (tried - 1) & 1;
        genome.value[i] = most ? 255 : 0;
        snprintf(name, sizeof(*zox_tst_gw_names), "%s %s %.2f", most ? "most" : "least", zox_tst_gw_genes.value[i].name,
            gene_value(&zox_tst_gw_genes.value[i], genome.value[i]));
    } else {
        snprintf(name, sizeof(*zox_tst_gw_names), "mixed %i", tried - ends + 1);
    }
    genome_set(world, character, &zox_tst_gw_genes, &genome);
    dispose_Genome(&genome);
    zox_setv(character, BodyDirty, zox_generate_body_start);
}

// its joints at rest as a bare skeleton's kind: its legs straight down, the rest from their tops
static zox_tst_loco_kind zox_tst_gw_kind(ecs* world, entity skeleton, const char* name) {
    zox_tst_loco_kind kind = { .name = name };
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    float3 top = float3_zero;
    for (int i = 0; i < bones->length; i++) {
        ik_leg leg;
        if (zox_has(bones->value[i], ThighBone) && ik_leg_find(world, bones->value[i], &leg)) {
            const float3 calf = zox_getv(leg.calf, BonePosition);
            top = zox_getv(leg.thigh, BonePosition);
            kind.upper = float3_distance(top, calf);
            kind.lower = float3_distance(calf, zox_getv(leg.foot, BonePosition));
            kind.across = fabsf(top.x);
            kind.legs++;
        }
    }
    kind.head = zox_getv(zox_get_link(world, skeleton, HeadBoneLink), BonePosition).y - top.y;
    for (int i = 0; i < bones->length; i++) {
        const entity e = bones->value[i];
        const float3 at = zox_getv(e, BonePosition);
        ik_arm arm;
        if (zox_has(e, HipsBone)) {
            kind.hips = at.y - top.y;
            kind.chest = zox_getv(zox_get_parent(world, e), BonePosition).y - top.y;
        } else if (zox_has(e, ShoulderBone) && at.x > 0 && ik_arm_find(world, e, &arm) && arm.length == 4) {
            for (byte j = 0; j < 4; j++) {
                const float3 joint = zox_getv(arm.bones[j], BonePosition);
                kind.arm[j] = (float3) { joint.x, joint.y - top.y, joint.z };
            }
        }
    }
    return kind;
}

// joints in the same places, within a hundredth of a leg
static byte zox_tst_gw_same(const zox_tst_loco_kind* a, const zox_tst_loco_kind* b) {
    const float near = 0.01f * (b->upper + b->lower);
    byte same = a->legs == b->legs && fabsf(a->upper - b->upper) < near && fabsf(a->lower - b->lower) < near &&
        fabsf(a->across - b->across) < near && fabsf(a->hips - b->hips) < near && fabsf(a->chest - b->chest) < near &&
        fabsf(a->head - b->head) < near;
    for (byte i = 0; i < 4; i++) {
        same &= float3_distance(a->arm[i], b->arm[i]) < near;
    }
    return same;
}

static byte zox_tst_genes_walk_ready(ecs* world) {
    static int step;
    static byte growing;
    zox_tst_progress(step * 10000 + zox_tst_gw_tried * 100 + growing);
    if (!step) {
        if (zox_tst_world_ready(world)) {
            zox_tst_box_stance = 0.25f;
            zox_tst_box_body_add(world, zox_tst_world_realm);
            zox_tst_box_arms_add(world, zox_tst_world_realm);
            zox_tst_gw_list(world);
            step = 1;
        }
        return 0;
    }
    if (step == 1) {
        const entity character = zox_tst_body_ready(world, 0, (float3) { 0, 1000, 0 });
        if (!character) {
            return 0;
        }
        zox_setv(character, Position3D, ((float3) { 0, 1000, 0 }));
        zox_setv(character, Velocity3D, float3_zero);
        zox_tst_waiting = "a body built from its genes";
        if (!zox_tst_box_body_built(world, character)) {
            return 0;
        }
        growing = !growing;
        if (growing) {
            zox_tst_gw_grow(world, character, zox_tst_gw_tried);
            return 0;
        }
        zox_tst_loco_kind* kind = &zox_tst_gw_kinds[zox_tst_gw_count];
        *kind = zox_tst_gw_kind(world, zox_get_link(world, character, SkeletonLink), zox_tst_gw_names[zox_tst_gw_count]);
        if (!zox_tst_gw_tried || !zox_tst_gw_same(kind, &zox_tst_gw_kinds[0])) {
            zox_log("[tst] genes_walk: %s, [%i] legs of [%.3f] and [%.3f], [%.3f] out, its head [%.3f] over them, an arm [%.3f]", kind->name,
                kind->legs, kind->upper, kind->lower, kind->across, kind->head, float3_distance(kind->arm[0], kind->arm[3]));
            zox_tst_gw_count++;
        }
        step += ++zox_tst_gw_tried == 1 + 2 * zox_tst_gw_genes.length + zox_tst_gw_mixed || zox_tst_gw_count == zox_tst_gw_tries;
        return 0;
    }
    zox_tst_loco_kinds_set(zox_tst_gw_kinds);
    if (step == 2) {
        zox_tst_loco_course_run(world, zox_tst_gw_count);
    } else if (step == 3) {
        zox_tst_lj_run(world, zox_tst_gw_count);
    } else {
        zox_tst_balance_shoved_all(world, zox_tst_gw_count);
    }
    zox_tst_loco_kinds_set(NULL);
    return ++step > 4;
}

static void zox_tst_genes_walk_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_gw_count >= 5, "only [%i] of [%i] bodies had joints of their own", zox_tst_gw_count, zox_tst_gw_tried);
    zox_tst_check(zox_tst_gw_kinds[0].legs && zox_tst_gw_kinds[0].arm[3].x, "a body with [%i] legs, its hand [%.2f] out",
        zox_tst_gw_kinds[0].legs, zox_tst_gw_kinds[0].arm[3].x);
    zox_tst_loco_kinds_set(zox_tst_gw_kinds);
    zox_tst_loco_course_check("genes_walk", zox_tst_gw_count);
    zox_tst_lj_judge("genes_walk", zox_tst_gw_count);
    zox_tst_balance_shoved_judge("genes_walk", zox_tst_gw_count);
    zox_tst_loco_kinds_set(NULL);
    dispose_Genes(&zox_tst_gw_genes);
}
