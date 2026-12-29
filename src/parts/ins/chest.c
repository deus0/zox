// a chest, shaped like a person's (a v from the shoulders): five ellipsoid blobs in its blueprint bounds (nsize)
//  - belly: narrow, at the bottom, up into the ribs
//  - ribs: wider, the upper chest
//  - yoke: the full width, a band where the shoulders join
//  - waist: between the belly and the ribs, so they're one body, not two blobs pinched together
//  - well fed, the belly's a ball low out front, its widest just over the belt and cut off flat at its bottom: the hips carry it on under
//    (hips_lobes)
//  - hump: up its back behind the yoke by its hunch, straight (0) inside the ribs
//  - flatter front to back than across, its depth is the realm's scale (zoxel's src/characters/sys/body_parts.c)
//  - its build (fun/build.c): muscle broadens the yoke (its shoulders) and ribs, fat rounds and widens the belly (out
//    front) and waist; across and front to back only, their heights kept
//  - clothes are fitted round the same blobs at every build (chest_fit_boxes, spawn_blueprint_shirt), stretched
//    across with the body's (parts' sys/combine.c)
#define chest_blobs_count 5
typedef struct {
    byte3 center;
    byte3 radius;   // a fill covers center ± radius (voctree_fill_ellipsoid), its size node is twice this
} chest_blob;

// a blob's radius: its height's, across and front to back parts of the bounds (inside its widest build's)
static inline byte3 chest_radius(byte3 nsize, float x, byte y, float z) {
    const byte3 most = part_build_bounds(nsize);
    return (byte3) { (byte) float_min(nsize.x * x, most.x / 2), y, (byte) float_min(nsize.z * z, most.z / 2) };
}

// its blobs at a build: from 0 across (centred on the widest), their backs on one line (the ribs'), the belly's out
//  front of it
static inline void get_chest_blobs(byte3 nsize, float3 build, chest_blob* blobs) {
    const byte top = 2 * (nsize.y / 2) - 1;     // the highest voxel, under the bounds' top
    const float m = build.x, f = build.y, h = build.z;
    const float round = 2 * float_max(f - 0.5f, 0);     // past an average build its belly is a round one
    // (its middle below its radius when round: lowest, its bottom in the hips)
    // the belly reaches up into the ribs, so they overlap where both are wide (top / 4 met only their tips: a pinch,
    //  tst realm_models)
    const byte3 belly = chest_radius(nsize, 0.22f + 0.04f * m + 0.2f * f, (byte) ((5 + 2 * round) * top / 16),
        0.3f + 0.04f * m + 0.38f * f - 0.18f * round);
    const byte3 ribs = chest_radius(nsize, 0.3f + 0.12f * m + 0.06f * f, (5 * top) / 16, 0.42f + 0.12f * m + 0.04f * f);
    const byte3 yoke = chest_radius(nsize, 0.36f + 0.28f * m, top / 8, 0.34f + 0.1f * m);
    const byte belly_middle = belly.y - (byte) lroundf(top * 0.27f * round), ribs_middle = top - ribs.y;
    const byte3 waist = chest_radius(nsize, 0.27f + 0.06f * m + 0.08f * f + 0.05f * round, (byte) ((ribs_middle - belly_middle) / 2 + 1),
        0.38f + 0.06f * m + 0.1f * f);
    const byte3 hump = chest_radius(nsize, 0.16f + 0.14f * h, (byte) lroundf(top * (0.15f + 0.03f * h)), 0.2f + 0.14f * h);
    const byte hump_back = (byte) lroundf(nsize.z * 0.44f * h);
    const byte cx = byte_max(byte_max(belly.x, ribs.x), byte_max(yoke.x, waist.x));
    const byte spine = byte_max(byte_max(ribs.z, hump.z + hump_back), byte_max(yoke.z, waist.z));
    // (a round one as far out, a ball at the front of it)
    blobs[0] = (chest_blob) { { cx, belly_middle, spine - ribs.z + belly.z + (byte) lroundf(nsize.z * 0.36f * round) }, belly };
    blobs[1] = (chest_blob) { { cx, top - ribs.y, spine }, ribs };
    blobs[2] = (chest_blob) { { cx, top - yoke.y - 1, spine }, yoke };
    // the waist joins them, between the belly's widest and the ribs' (the shirt reads 0 to 2 by place)
    blobs[3] = (chest_blob) { { cx, (belly_middle + ribs_middle) / 2, spine }, waist };
    blobs[4] = (chest_blob) { { cx, (byte) lroundf(ribs_middle + top * 0.12f * h), spine - hump_back }, hump };
}

// how far the shoulders sit above centred on the chest, in body voxels (character_body_spawn_system): level with the yoke
static inline int body_shoulder_offset_y() {
    const short chest_width = octree_size(body_limb_depth());
    return (5 * int_floorf(0.56f * chest_width)) / 8;
}

// how far the shoulders dig into the chest's sides, in body voxels: 2 at Block Res 4, scaled with it so a finer body
//  keeps its shape (the shoulders' tips under the shirt's sleeves)
static inline byte body_shoulder_dig() {
    return body_limb_depth() > 4 ? 2 << (body_limb_depth() - 4) : 2;
}

// the box a blob fills: its corner (below 0 where it's cut off) and size, in voxels
static inline void chest_blob_box(chest_blob blob, int3* corner, byte3* size) {
    *corner = (int3) { blob.center.x - blob.radius.x, blob.center.y - blob.radius.y, blob.center.z - blob.radius.z };
    *size = (byte3) { 2 * blob.radius.x + 1, 2 * blob.radius.y + 1, 2 * blob.radius.z + 1 };
}

// the boxes clothes fit round the chest's blobs (chest_blob_box) at every build (the game's, builds[0] the one they're
//  fitted to: part_builds_spawn's first), each build's sized as the first's (a body's clothes stretched across with its
//  chest, parts' sys/combine.c, back to its own): the first's or more, a fat belly out front, a muscular yoke broad
static inline void chest_fit_boxes(byte3 nsize, const float3* builds, byte builds_count, int3* corners, byte3* sizes) {
    const float3 middle = body_build_middle;    // none given: an average build's alone
    if (!builds || !builds_count) {
        builds = &middle;
        builds_count = 1;
    }
    float2 average = float2_one;
    float3 low[chest_blobs_count], high[chest_blobs_count];
    for (byte b = 0; b < builds_count; b++) {
        chest_blob blobs[chest_blobs_count];
        get_chest_blobs(nsize, builds[b], blobs);
        // its bounds (its blobs start at 0 across)
        float2 bounds = float2_zero;
        for (byte i = 0; i < chest_blobs_count; i++) {
            bounds.x = float_max(bounds.x, blobs[i].center.x + blobs[i].radius.x + 1);
            bounds.y = float_max(bounds.y, blobs[i].center.z + blobs[i].radius.z + 1);
        }
        if (!b) {
            average = bounds;
        }
        const float x = average.x / bounds.x, z = average.y / bounds.y;
        for (byte i = 0; i < chest_blobs_count; i++) {
            int3 corner;
            byte3 size;
            chest_blob_box(blobs[i], &corner, &size);
            const float3 a = { corner.x * x, corner.y, corner.z * z };
            const float3 c = { (corner.x + size.x) * x, corner.y + size.y, (corner.z + size.z) * z };
            low[i] = b ? float3_min(low[i], a) : a;
            high[i] = b ? float3_max(high[i], c) : c;
        }
    }
    for (byte i = 0; i < chest_blobs_count; i++) {
        corners[i] = (int3) { (int) floorf(low[i].x), (int) low[i].y, (int) floorf(low[i].z) };
        sizes[i] = (byte3) { (byte) ceilf(high[i].x) - corners[i].x, (byte) (high[i].y - corners[i].y),
            (byte) ceilf(high[i].z) - corners[i].z };
    }
}

// the chest's blobs at a build, as lobes (their sizes twice their radii)
byte chest_lobes(part_shape shape, float3 build, byte3* centres, byte3* sizes, byte capacity) {
    if (!part_lobes_fit("chest", chest_blobs_count, capacity)) {
        return 0;
    }
    chest_blob blobs[chest_blobs_count];
    get_chest_blobs(shape.nsize, build, blobs);
    for (byte i = 0; i < chest_blobs_count; i++) {
        centres[i] = blobs[i].center;
        sizes[i] = byte3_scale(blobs[i].radius, 2);
    }
    return chest_blobs_count;
}

// its blobs at a build (chest_lobes, its other builds' models part_builds_spawn)
entity spawn_blueprint_chest(ecs* world, entity realm, part_shape shape, byte depth, color chest_color, color bone, float3 build) {
    byte3 centres[chest_blobs_count], sizes[chest_blobs_count];
    entity shapes[chest_blobs_count];
    const char* names[] = { "belly", "ribs", "yoke", "waist", "ribs" };
    chest_lobes(shape, build, centres, sizes, chest_blobs_count);
    for (byte i = 0; i < chest_blobs_count; i++) {
        shapes[i] = child_named(world, realm, zox_id(Shape3), names[i]);
    }
    return spawn_blueprint_build_lobes(world, "chest", chest_color, bone, shapes, depth, centres, sizes, chest_blobs_count);
}
