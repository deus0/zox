// a clump of leaves: a round flatter under its middle, its edge broken into tufts
//  - lighter on top and out, darker under and in the hollows between tufts
typedef struct {
    float3 centre, radius;      // in voxels
    float rough;                // how much of its radius is tufts
    uint salt;
} LimbClump;

static inline float3 clump_off(const LimbClump* clump, int3 p) {
    return (float3) { (p.x + 0.5f - clump->centre.x) / clump->radius.x, (p.y + 0.5f - clump->centre.y) / clump->radius.y,
        (p.z + 0.5f - clump->centre.z) / clump->radius.z };
}

static inline float clump_out(float3 off) {
    const float under = off.y < 0 ? off.y * 1.5f : off.y;
    return sqrtf(off.x * off.x + under * under + off.z * off.z);
}

static inline float clump_tuft(const LimbClump* clump, int3 p) {
    return perlin3(p.x, p.y, p.z, 0.23, clump->salt);
}

static inline float clump_leaf(const LimbClump* clump, int3 p) {
    return motif_unit(motif_hash(clump->salt, p.x, p.y, p.z));
}

// is a voxel in it: it and every one from it in to the solid middle, so no leaf floats by itself
static byte clump_has(const LimbClump* clump, int3 p) {
    for (;;) {
        const float3 off = clump_off(clump, p);
        const float out = clump_out(off);
        if (out < 1 - clump->rough * 1.45f) {
            return 1;
        }
        if (out > 1 - clump->rough * (1.1f - clump_tuft(clump, p) + 0.35f * clump_leaf(clump, p))) {
            return 0;
        }
        const float x = fabsf(p.x + 0.5f - clump->centre.x), y = fabsf(p.y + 0.5f - clump->centre.y);
        const float z = fabsf(p.z + 0.5f - clump->centre.z);
        if (fmaxf(x, fmaxf(y, z)) <= 1) {
            return 1;
        }
        if (x >= y && x >= z) {
            p.x += off.x > 0 ? -1 : 1;
        } else if (y >= z) {
            p.y += off.y > 0 ? -1 : 1;
        } else {
            p.z += off.z > 0 ? -1 : 1;
        }
    }
}

static void clump_draw(const LimbDraw* draw, const LimbClump* clump, float tone, byte bone) {
    const int n = draw->length;
    const float3 centre = clump->centre, radius = clump->radius;
    for (int x = limb_bound(centre.x - radius.x, n); x <= limb_bound(centre.x + radius.x, n); x++)
    for (int y = limb_bound(centre.y - radius.y, n); y <= limb_bound(centre.y + radius.y, n); y++)
    for (int z = limb_bound(centre.z - radius.z, n); z <= limb_bound(centre.z + radius.z, n); z++) {
        const int3 p = { x, y, z };
        const float3 off = clump_off(clump, p);
        const float out = clump_out(off);
        if (out > 1 || !clump_has(clump, p)) {
            continue;
        }
        // its inside one shade, so the octree collapses
        const float light = out < 1 - clump->rough * 1.45f - 0.2f ? 0.25f :
            0.68f + tone + 0.48f * off.y + (clump_tuft(clump, p) - 0.5f) * 1.3f + (clump_leaf(clump, p) - 0.5f) * 0.45f;
        limb_voxel_set(draw, (byte3) { x, y, z }, limb_shade(draw->range, light), bone);
    }
}
