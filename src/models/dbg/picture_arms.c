// how thick a body's arms are along them and whether they hold together, ours and the other's: what its surface and its outline are measured by leaves them out
//  - along the arm's own line, so a pose doesn't count, and up from the tips of its fingers, as where it leaves a trunk isn't the same on two
//  - what's past the trunk is an arm, so it's to be held away from it
#define picture_arm_step 4                  // told each so many hundredths of its height
#define picture_arm_steps 10                // up to its shoulder
#define picture_arm_hand 10                 // hundredths from its tip that are its hand, the thinnest is over it
#define picture_arm_low 0.2f                // of its height, under it there's only a leg
#define picture_arm_least 32                // voxels, fewer is no arm

typedef struct {
    float wide[picture_arm_steps];          // as wide as a round one would be, hundredths of its height, 0 past its shoulder
    float thinnest;
    float gap;                              // how far from its tip there's nothing of it, 0 it's whole
    int voxels;
} PictureArm;

static inline float picture_arm_wide(float area) {
    return 2 * sqrtf(area / M_PI);
}

// way: -1 the one to the left, 1 to the right
static PictureArm picture_arm_measure(const PictureVoxels* v, const PictureShape* s, sbyte way) {
    PictureArm arm = { 0 };
    const int high = s->high - s->low, from = s->low + high * picture_arm_low;
    const float each = 100.0f / high;
    int room = 1024;
    float3* places = malloc(room * sizeof(float3));
    float3 middle = float3_zero;
    for (int y = from; y < s->chin; y++) for (int x = way > 0 ? s->rows[y].right + 1 : 0; x < (way > 0 ? v->side : s->rows[y].left); x++) for (int z = 0; z < v->side; z++) {
        if (picture_voxel(v, x, y, z)) {
            if (arm.voxels == room) {
                room *= 2;
                places = realloc(places, room * sizeof(float3));
            }
            places[arm.voxels] = (float3) { x, y, z };
            middle = float3_add(middle, places[arm.voxels++]);
        }
    }
    if (arm.voxels < picture_arm_least) {
        free(places);
        return arm;
    }
    middle = float3_scale(middle, 1.0f / arm.voxels);
    // the line it's longest along
    float3 line = { way, -1, 0 };
    for (byte i = 0; i < 16; i++) {
        float3 next = float3_zero;
        for (int j = 0; j < arm.voxels; j++) {
            const float3 off = float3_sub(places[j], middle);
            next = float3_add(next, float3_scale(off, float3_dot(off, line)));
        }
        line = float3_normalize(next);
    }
    float tip = -1e6f, end = 1e6f;
    for (int j = 0; j < arm.voxels; j++) {
        const float at = float3_dot(float3_sub(places[j], middle), line);
        tip = fmaxf(tip, at);
        end = fminf(end, at);
    }
    // a slice a voxel thick, by how far it is from its tip
    const int slices = tip - end + 1;
    int* area = calloc(slices, sizeof(int));
    for (int j = 0; j < arm.voxels; j++) {
        area[int_min(slices - 1, tip - float3_dot(float3_sub(places[j], middle), line))]++;
    }
    for (int i = 0; i < slices && !arm.gap; i++) {
        arm.gap = area[i] ? 0 : fmaxf(each, i * each);
    }
    // the mean of three, as a slice across voxels has now more of them and now fewer. Its last part is cut slanting, where it leaves the trunk
    const int last = slices * 0.85f;
    for (int i = 1; i < last && i < slices - 1; i++) {
        const float wide = picture_arm_wide((area[i - 1] + area[i] + area[i + 1]) / 3.0f) * each;
        const int step = i * each / picture_arm_step;
        if (step < picture_arm_steps && !arm.wide[step] && i * each >= (step + 0.5f) * picture_arm_step) {
            arm.wide[step] = wide;
        }
        if (i * each > picture_arm_hand) {
            arm.thinnest = arm.thinnest ? fminf(arm.thinnest, wide) : wide;
        }
    }
    free(area);
    free(places);
    return arm;
}

// both of a body's arms, as told: the thinner of the two at each place
static void picture_arms_log(const PictureVoxels* two, const PictureShape* shapes, const char* name) {
    char text[2][256];
    float thinnest[2];
    for (byte j = 0; j < 2; j++) {
        const PictureArm left = picture_arm_measure(&two[j], &shapes[j], -1), right = picture_arm_measure(&two[j], &shapes[j], 1);
        const char* whose = j ? "the other's" : "its";
        if (left.voxels < picture_arm_least || right.voxels < picture_arm_least) {
            zox_log("[picture] %s: quality of arms, %s aren't apart from its trunk", name, whose);
            return;
        }
        thinnest[j] = fminf(left.thinnest, right.thinnest);
        const float gap = fmaxf(left.gap, right.gap);
        if (gap) {
            zox_log("[picture] %s: quality of arms, !! one of %s is broken, %.1f from its tip", name, whose, gap);
        }
        int at = 0;
        for (byte i = 0; i < picture_arm_steps && left.wide[i] && right.wide[i]; i++) {
            at += snprintf(text[j] + at, sizeof(text[j]) - at, " %.1f", fminf(left.wide[i], right.wide[i]));
        }
    }
    zox_log("[picture] %s: quality of arms, %.1f wide at the thinnest, the other %.1f; from its tip each %i hundredths%s, the other%s", name, thinnest[0], thinnest[1], picture_arm_step, text[0], text[1]);
}
