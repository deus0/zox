// tst: light_sheet, how thin things face in their light, in a cube of 128 and one of 256 (they look further round them)
//  - cloth a voxel thick has air on both its sides: each voxel still faces as its neighbours do, out from the body (a leaning, waving sheet behind a
//    block, as a coat's tail hangs)
//  - a lock of hair three voxels thick isn't cloth: each faces out from the lock's own middle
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

static void zox_tst_light_sheet_check(ecs* world) {
    (void) world;
    zox_tst_light_sheet_of(128);
    zox_tst_light_sheet_of(256);
}
