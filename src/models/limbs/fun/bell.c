// a bell: a hollow dome, open under, its skirt drawn in a little and scalloped into lobes, deeper toward its rim
//  - lighter up its top and at its rim, darker in the grooves between its lobes
typedef struct {
    float3 centre;              // its widest, in voxels
    float radius, height, skirt, rim, wall;     // rim: its radius there, of its widest, 0 it closes (a ball)
    float lobes, rough, turn;   // how many, how deep of its radius, and which way the first points
} LimbBell;

#define bell_rim 2.0f           // voxels of its rim

// its lobes at an angle round it, -1 in a groove to 1 on one
static inline float bell_lobe(const LimbBell* bell, float3 off) {
    return cosf(bell->lobes * (atan2f(off.z, off.x) + bell->turn));
}

// how far down it goes there
static inline float bell_edge(const LimbBell* bell, float lobe) {
    return bell->skirt * (1 + bell->rough * lobe);
}

// how far a voxel is in from its outside, under 0 outside of it
static float bell_inside(const LimbBell* bell, float3 off, float lobe) {
    const float edge = bell_edge(bell, lobe), out = sqrtf(off.x * off.x + off.z * off.z);
    if (off.y < -edge) {
        return -1;
    }
    const float open = clampf(0.5f - 0.5f * off.y / bell->height, 0, 1);         // its lobes flatten out up to its top
    const float radius = bell->radius * (1 + 0.4f * bell->rough * lobe * open * open);
    if (off.y < 0) {
        const float down = off.y / fmaxf(1, bell->skirt);
        return radius * (1 - (1 - bell->rim) * down * down) - out;
    }
    const float x = out / radius, y = off.y / bell->height, far = sqrtf(x * x + y * y);
    return far < 0.01f ? bell->radius : (1 / far - 1) * sqrtf(out * out + off.y * off.y);
}

static float bell_light(const LimbBell* bell, float3 off, float lobe) {
    if (off.y < bell_rim - bell_edge(bell, lobe)) {
        return 1;
    }
    return 0.3f + 0.45f * fmaxf(0, off.y / bell->height) + 0.2f * lobe;
}

static void bell_draw(const LimbDraw* draw, const LimbBell* bell, byte bone) {
    const float wide = bell->radius * (1 + bell->rough) + 1, low = bell->skirt * (1 + bell->rough) + 1;
    const float3 at = bell->centre;
    const int n = draw->length;
    for (int x = limb_bound(at.x - wide, n); x <= limb_bound(at.x + wide, n); x++)
    for (int y = limb_bound(at.y - low, n); y <= limb_bound(at.y + bell->height + 1, n); y++)
    for (int z = limb_bound(at.z - wide, n); z <= limb_bound(at.z + wide, n); z++) {
        const float3 off = float3_sub((float3) { x + 0.5f, y + 0.5f, z + 0.5f }, at);
        const float lobe = bell_lobe(bell, off), inside = bell_inside(bell, off, lobe);
        if (inside >= 0 && inside <= bell->wall) {
            limb_voxel_set(draw, (byte3) { x, y, z }, limb_shade(draw->range, bell_light(bell, off, lobe)), bone);
        }
    }
}
