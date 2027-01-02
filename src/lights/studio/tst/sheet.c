// tst: light_sheet, how thin things face in their light, in a cube of 128 and one of 256 (they look further round them)
//  - cloth a voxel thick has air on both its sides: each voxel still faces as its neighbours do, out from the body (a leaning, waving sheet behind a
//    block, as a coat's tail hangs)
//  - a lock of hair three voxels thick isn't cloth: each faces out from the lock's own middle
//  - a skirt a voxel thick: not one of its voxels faces in, a dark dot on it (cubes of 64 and 128, and one of 256)
//  - a skirt just off the hips faces out, not along the gap behind it
//  - run: bash bsh/tst.sh light_sheet
static void zox_tst_light_sheet_put(PictureVoxels* v, int x, int y, int z) {
    v->grid[((size_t) x * v->side + y) * v->side + z] = 1;
}

static void zox_tst_light_sheet_of(int side) {
    PictureVoxels v = { .side = side, .grid = calloc((size_t) side * side * side, 1) };
    for (int y = 20; y < 110; y++) {
        for (int z = 30; z < 98; z++) {
            for (int x = 10; x < 40 && y > 80; x++) {
                zox_tst_light_sheet_put(&v, x, y, z);
            }
            zox_tst_light_sheet_put(&v, roundf(60 + y * 0.3f + 4 * sinf(z * 0.1f)), y, z);
        }
        for (int i = 0; i < 9; i++) {
            zox_tst_light_sheet_put(&v, 20 + i / 3, y, 110 + i % 3);
        }
    }
    picture_voxels_seen(&v);
    VoxelsLight l = create_voxels_light(&v);
    int count = 0, right = 0, hairs = 0, out = 0;
    for (int i = 0; i < v.count; i++) {
        const int3 p = v.places[i];
        if (p.y <= 26 || p.y >= 104) {
            continue;                                   // not their edges
        }
        if (p.z >= 110) {
            hairs++;
            out += float3_dot(l.normals[i], float3_normalize((float3) { p.x - 21, 0, p.z - 111 })) > 0.7f;
        } else if (p.x >= 40 && p.z > 36 && p.z < 92) {
            count++;
            right += float3_dot(l.normals[i], float3_normalize((float3) { 1, -0.3f, -0.4f * cosf(p.z * 0.1f) })) > 0.85f;
        }
    }
    zox_tst_check(count > 4000 && right > count * 0.97f, "in [%i], [%i] of the sheet's [%i] voxels face as it does", side, right, count);
    zox_tst_check(hairs > 500 && out > hairs * 0.97f, "in [%i], [%i] of the lock's [%i] voxels face out of it", side, out, hairs);
    dispose_voxels_light(&l);
    dispose_picture_voxels(&v);
}

// a skirt a voxel thick round two legs, so steep: its steps pull its voxels in as often as out
static float zox_tst_light_skirt_wide(int side, float slope, int y) {
    return side * 0.1f + (side * 0.55f - y) * slope;
}

static void zox_tst_light_skirt_of(int side, float slope) {
    PictureVoxels v = { .side = side, .grid = calloc((size_t) side * side * side, 1) };
    const int low = side * 0.3f, high = side * 0.55f;
    for (int y = 2; y < side - 4; y++) for (int x = 1; x < side - 1; x++) for (int z = 1; z < side - 1; z++) {
        const float dx = x - side / 2, dz = z - side / 2, far = hypotf(dx, dz);
        const byte leg = y < high && hypotf(dx, fabsf(dz) - side * 0.05f) < side * 0.035f;
        const byte skirt = y >= low && y < high && roundf(far) == roundf(zox_tst_light_skirt_wide(side, slope, y));
        if (leg || skirt || (y >= high && far < side * 0.1f)) {
            zox_tst_light_sheet_put(&v, x, y, z);
        }
    }
    picture_voxels_seen(&v);
    VoxelsLight l = create_voxels_light(&v);
    int count = 0, right = 0, dark = 0;
    for (int i = 0; i < v.count; i++) {
        const int3 p = v.places[i];
        const float dx = p.x - side / 2, dz = p.z - side / 2, far = hypotf(dx, dz);
        if (p.y > low + 2 && p.y < high - 6 && roundf(far) == roundf(zox_tst_light_skirt_wide(side, slope, p.y))) {
            count++;
            right += float3_dot(l.normals[i], float3_normalize((float3) { dx / far, slope, dz / far })) > 0.8f;
            dark += l.open[i] < 0.6f;
        }
    }
    zox_tst_check(count > 300 && right == count && !dark, "in [%i], of a skirt's [%i] voxels [%i] face out, [%i] see little sky", side, count, right, dark);
    dispose_voxels_light(&l);
    dispose_picture_voxels(&v);
}

// cloth just off a body: a skirt leaving hips that are wider than deep, a gap of a voxel or a few behind it
static void zox_tst_light_hips_of(int side) {
    PictureVoxels v = { .side = side, .grid = calloc((size_t) side * side * side, 1) };
    const float slope = 0.2f, deep = 0.7f;
    const int high = side * 0.55f, low = high - side * 0.06f;
    for (int y = 2; y < high + 10; y++) for (int x = 1; x < side - 1; x++) for (int z = 1; z < side - 1; z++) {
        const float far = hypotf(x - side / 2, (z - side / 2) / deep);
        if (far < side * 0.1f || (y >= low - 10 && y <= high && roundf(far) == roundf(side * 0.1f + (high - y) * slope))) {
            zox_tst_light_sheet_put(&v, x, y, z);
        }
    }
    picture_voxels_seen(&v);
    VoxelsLight l = create_voxels_light(&v);
    int count = 0, right = 0;
    for (int i = 0; i < v.count; i++) {
        const int3 p = v.places[i];
        const float dx = p.x - side / 2, dz = (p.z - side / 2) / deep;
        const float3 out = float3_normalize((float3) { dx, 0, dz / deep });
        if (p.y >= low && p.y <= high && roundf(hypotf(dx, dz)) == roundf(side * 0.1f + (high - p.y) * slope) &&
            !picture_voxel(&v, p.x + roundf(out.x), p.y, p.z + roundf(out.z)))
        {
            count++;
            right += float3_dot(l.normals[i], float3_normalize((float3) { out.x, slope, out.z })) > 0.5f;
        }
    }
    zox_tst_check(count > 100 && right == count, "in [%i], [%i] of the [%i] voxels of a skirt just off the hips face out", side, right, count);
    dispose_voxels_light(&l);
    dispose_picture_voxels(&v);
}

static void zox_tst_light_sheet_check(ecs* world) {
    (void) world;
    zox_tst_light_sheet_of(128);
    zox_tst_light_sheet_of(256);
    for (int side = 64; side <= 128; side *= 2) {
        zox_tst_light_skirt_of(side, 0.2f);
        zox_tst_light_skirt_of(side, 0.35f);
        zox_tst_light_skirt_of(side, 0.5f);
    }
    zox_tst_light_skirt_of(256, 0.35f);
    zox_tst_light_hips_of(256);
}
