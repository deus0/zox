// a person's bones: standing, its arms a little out, looking to +z, its left to +x. Lengths in heads, turned into voxels as they're added
//  - at ease its weight goes on its left leg: its hips tilt up on that side, its shoulders the other way, its right leg stands out, its left arm bends
#define skeleton_fat_out 10       // degrees a heavy one's arms hang further out, round its sides
#define skeleton_neck_lean 0.12f  // how far forward a neck goes to its head, of its length
typedef struct {
    float tall, heads, legs, knee, ankle, neck, shoulders, slope, shoulders_back, hips, waist, arms, elbow, hand, foot, frame, arch, arms_out, elbow_bend, stance,
        toes_out, muscle, fat, fat_low, jaw, ease, sway;
} SkeletonLook;

typedef struct {
    ModelLimbs* limbs;
    entity pin;
    float3 foot;                // the floor under its middle, in voxels
    float head;                 // a head's voxels
} SkeletonDraw;

typedef struct {
    float3 at, up, across;
} SkeletonFrame;                // a joint of its middle and how it's tilted

static int skeleton_bone(const SkeletonDraw* draw, int parent, byte part, sbyte side, float3 from, float3 to) {
    add_to_ModelLimbs(draw->limbs, ((ModelLimb) { .pin = draw->pin, .parent = parent, .count = 1, .bone = 1, .part = part, .side = side,
        .from = float3_add(draw->foot, float3_scale(from, draw->head)), .to = float3_add(draw->foot, float3_scale(to, draw->head)) }));
    return draw->limbs->length - 1;
}

// a way down from a joint: out degrees to a side, forward degrees to the front
static inline float3 skeleton_way(float out, float forward, sbyte side) {
    const float a = out * degreesToRadians, b = forward * degreesToRadians;
    return (float3) { side * sinf(a) * cosf(b), -cosf(a) * cosf(b), sinf(b) };
}

static inline float3 skeleton_on(float3 from, float3 way, float length) {
    return float3_add(from, float3_scale(way, length));
}

// tilt degrees: its left side up
static inline SkeletonFrame skeleton_frame(float3 at, float tilt) {
    const float a = tilt * degreesToRadians;
    return (SkeletonFrame) { at, { -sinf(a), cosf(a), 0 }, { cosf(a), sinf(a), 0 } };
}

static inline float3 skeleton_off(const SkeletonFrame* frame, float across, float up, float front) {
    return float3_add(skeleton_on(skeleton_on(frame->at, frame->across, across), frame->up, up), (float3) { 0, 0, front });
}

static void skeleton_arm(const SkeletonDraw* draw, const SkeletonLook* l, int chest, const SkeletonFrame* nape, sbyte side) {
    const float back = -0.1f * l->arch - l->shoulders_back, arm = l->arms * l->heads, ease = side > 0 ? l->ease : 0;
    const float out = l->arms_out + 14 * ease, bend = l->elbow_bend + 38 * ease;
    const float3 joint = skeleton_off(nape, side * l->shoulders * 0.5f, -l->slope, back);
    const int shoulder = skeleton_bone(draw, chest, body_shoulder, side, skeleton_off(nape, side * l->shoulders * 0.1f, l->neck * 0.32f, back), joint);
    const float3 elbow = skeleton_on(joint, skeleton_way(out, -bend * 0.25f, side), arm * l->elbow);
    // below its elbow an arm hangs a little nearer, one held out stays nearly straight
    const float3 wrist = skeleton_on(elbow, skeleton_way(l->arms_out - fminf(l->arms_out * 0.25f, 6) - 1.6f * ease * l->arms_out, bend * 0.9f, side), arm * (1 - l->elbow));
    const int upper = skeleton_bone(draw, shoulder, body_upper_arm, side, joint, elbow);
    const int fore = skeleton_bone(draw, upper, body_forearm, side, elbow, wrist);
    skeleton_bone(draw, fore, body_hand, side, wrist, skeleton_on(wrist, skeleton_way(l->arms_out - fminf(l->arms_out * 0.65f, 16) - ease * l->arms_out, bend * 0.8f, side), l->hand));
}

static void skeleton_leg(const SkeletonDraw* draw, const SkeletonLook* l, int hips, const SkeletonFrame* pelvis, sbyte side) {
    const float hip = l->legs * l->heads, turn = (l->toes_out + (side < 0 ? 10 : 4) * l->ease) * degreesToRadians, free = side < 0 ? l->ease : 0;
    const float3 joint = skeleton_off(pelvis, side * l->hips * 0.5f, 0, 0);
    const float3 ankle = { side * l->stance * 0.5f - 0.12f * free, l->ankle, -1.15f * l->arch + 0.1f * free };
    // its knee is where both bones reach, bent to the front and as its foot looks
    const float thigh_length = (hip - l->ankle) * (1 - l->knee), shin_length = (hip - l->ankle) * l->knee;
    const float3 line = float3_sub(ankle, joint);
    const float reach = fminf(float3_length(line), (thigh_length + shin_length) * 0.999f);
    const float along = (reach * reach + thigh_length * thigh_length - shin_length * shin_length) / (2 * reach);
    const float bend = sqrtf(fmaxf(0, thigh_length * thigh_length - along * along));
    const float3 toes = { side * sinf(turn), 0, cosf(turn) };
    const float3 knee = skeleton_on(skeleton_on(joint, float3_normalize(line), along), toes, bend);
    const int thigh = skeleton_bone(draw, hips, body_thigh, side, joint, knee);
    const int shin = skeleton_bone(draw, thigh, body_shin, side, knee, ankle);
    const float3 heel = skeleton_on((float3) { ankle.x, 0, ankle.z }, toes, -0.24f * l->foot);
    skeleton_bone(draw, shin, body_foot, side, heel, skeleton_on(heel, toes, l->foot));
}

static void skeleton_grow(const SkeletonDraw* draw, const SkeletonLook* l) {
    const float hip = l->legs * l->heads, back = l->heads - 1 - l->neck - hip, arch = l->arch, ease = l->ease;
    const SkeletonFrame pelvis = skeleton_frame((float3) { 0.1f * ease * l->sway, hip - 0.01f * ease, 0 }, 4 * ease * l->sway);
    const SkeletonFrame waist = skeleton_frame(skeleton_off(&pelvis, 0, back * 0.27f, arch * 0.7f), ease);
    const SkeletonFrame ribs = skeleton_frame(skeleton_off(&waist, 0, back * 0.21f, -arch * 0.3f), -3 * ease);
    const SkeletonFrame nape = skeleton_frame(skeleton_off(&ribs, 0, back * 0.52f, -arch * 1.5f), -3 * ease);
    const SkeletonFrame chin = skeleton_frame(skeleton_off(&nape, 0, l->neck, arch * 0.6f + l->neck * skeleton_neck_lean), 2 * ease);
    const int hips = skeleton_bone(draw, -1, body_hips, 0, skeleton_off(&pelvis, 0, -0.08f, 0), waist.at);
    const int middle = skeleton_bone(draw, hips, body_waist, 0, waist.at, ribs.at);
    const int chest = skeleton_bone(draw, middle, body_chest, 0, ribs.at, nape.at);
    const int neck = skeleton_bone(draw, chest, body_neck, 0, nape.at, skeleton_off(&chin, 0, 0.3f, 0.01f));
    skeleton_bone(draw, neck, body_head, 0, chin.at, skeleton_off(&chin, 0, 1, 0));
    for (sbyte side = 1; side >= -1; side -= 2) {
        skeleton_arm(draw, l, chest, &nape, side);
        skeleton_leg(draw, l, hips, &pelvis, side);
    }
}
