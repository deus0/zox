// a limb's piece drawn into a model: its voxels only where there's air, so limbs keep their own where they meet
//  - its sides ridged along it as bark, lighter on top; its inside one shade, so the octree collapses
typedef struct {
    VoxelNode* voxels;
    BoneNode* bones;
    byte depth;
    int length;         // voxels a side
    byte2 range;        // its shades, darkest first
    uint salt;
} LimbDraw;

static inline float unit_clamp(float value) {
    return value < 0 ? 0 : value > 1 ? 1 : value;
}

// a shade of range by how light it is, 0 to 1
static inline byte limb_shade(byte2 range, float light) {
    return range.x + (int) (unit_clamp(light) * (range.y - range.x) + 0.5f);
}

static inline void limb_voxel_set(const LimbDraw* draw, byte3 p, byte voxel, byte bone) {
    if (!getv_VoxelNode(draw->voxels, draw->depth, p)) {
        set_VoxelNode(draw->voxels, draw->depth, p, voxel);
        set_BoneNode(draw->bones, draw->depth, p, bone);
    }
}

static inline int limb_bound(float value, int length) {
    return int_max(0, int_min(length - 1, (int) floorf(value)));
}

// bark: how deep its grooves are (voxels), along: how far up its limb the piece starts (the grooves run on)
static void limb_draw(const LimbDraw* draw, float3 from, float3 to, float2 radius, float bark, float along, byte bone) {
    const float3 line = float3_sub(to, from);
    const float length = float3_length(line);
    if (length < 0.01f) {
        return;
    }
    const float3 up = float3_scale(line, 1 / length);
    const float3 side = float3_normalize(float3_cross(up, fabsf(up.y) < 0.9f ? (float3) { 0, 1, 0 } : (float3) { 1, 0, 0 }));
    const float3 other = float3_cross(up, side);
    const float widest = fmaxf(radius.x, radius.y) + bark;
    const int n = draw->length;
    for (int x = limb_bound(fminf(from.x, to.x) - widest, n); x <= limb_bound(fmaxf(from.x, to.x) + widest, n); x++)
    for (int y = limb_bound(fminf(from.y, to.y) - widest, n); y <= limb_bound(fmaxf(from.y, to.y) + widest, n); y++)
    for (int z = limb_bound(fminf(from.z, to.z) - widest, n); z <= limb_bound(fmaxf(from.z, to.z) + widest, n); z++) {
        const float3 off = float3_sub((float3) { x + 0.5f, y + 0.5f, z + 0.5f }, from);
        const float t = unit_clamp(float3_dot(off, up) / length);
        const float3 out = float3_sub(off, float3_scale(line, t));
        const float distance = float3_length(out), r = radius.x + (radius.y - radius.x) * t;
        if (distance > r + bark) {
            continue;
        }
        if (distance < r - bark - 1.8f) {
            limb_voxel_set(draw, (byte3) { x, y, z }, limb_shade(draw->range, 0.4f), bone);
            continue;
        }
        // ridges round it, long up it: a circle through noise stretched along the limb
        const float a = float3_dot(out, side) / (distance + 0.01f), b = float3_dot(out, other) / (distance + 0.01f);
        const float ridges = fmaxf(1.2f, r * 0.55f);
        const float ridge = perlin3(a * ridges, b * ridges, (along + t * length) * 0.09f, 1, draw->salt);
        if (distance > r + bark * (ridge * 2 - 1)) {
            continue;
        }
        const float grain = motif_unit(motif_hash(draw->salt, x, y / 3, z)) - 0.5f;
        const float light = 0.5f + (ridge - 0.5f) * 2.2f + 0.16f * out.y / (distance + 0.01f) + grain * 0.3f;
        limb_voxel_set(draw, (byte3) { x, y, z }, limb_shade(draw->range, light), bone);
    }
}
