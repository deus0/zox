// tst: cloth_drape, a tube of cloth let fall on two boxes, a narrow one under a wide one (models/wear's tube_hang on a grid set by hand)
//  - it hangs straight from the wide one, not in to the narrow, and is nowhere in either; the same again is the same, cell by cell. The threads round it meet
//  - run: bash bsh/tst.sh cloth_drape
#define zox_tst_cd_size 32

static byte* zox_tst_cd_cloth(const wear_body* body, const byte* flesh) {
    const int cells = zox_tst_cd_size * zox_tst_cd_size * zox_tst_cd_size;
    wear_grid g = { .body = body, .flesh = flesh, .cloth = calloc(cells, 1), .shaded = calloc(cells, 1), .threads = calloc(cells, 1), .size = int3_single(zox_tst_cd_size),
        .high = { zox_tst_cd_size, zox_tst_cd_size } };
    const wear_look look = { .loose = 1, .fall = 1, .voxel = 1 };
    wear_tube tube = { .parts = { 0, 1, 1 } };
    tube_hang(&g, &tube, &look);
    free(g.shaded);
    free(g.threads);
    return g.cloth;
}

// steps round a ring where the thread isn't the last one or the next
static int zox_tst_cd_threads(int fours) {
    float2 ring[30];
    int wrong = 0;
    tube_ways(30, ring);
    const int steps = fours * 4 * 20;
    byte last = tube_thread(ring, 30, fours, (float2) { 0, 0 }, ring[0]), changes = 0;
    for (int i = 1; i <= steps; i++) {
        const float angle = 2 * (float) M_PI * (i + 0.5f) / steps;
        const byte thread = tube_thread(ring, 30, fours, (float2) { 0, 0 }, (float2) { cosf(angle), sinf(angle) });
        wrong += thread != last && thread != last % 4 + 1;
        changes += thread != last;
        last = thread;
    }
    return changes == fours * 4 ? wrong : -1;
}

static byte zox_tst_cloth_drape_ready(ecs* world) {
    return 1;
}

static void zox_tst_cloth_drape_check(ecs* world) {
    const int size = zox_tst_cd_size, cells = size * size * size;
    const wear_body body = { .slots = { zox_slot_core, zox_slot_hips }, .parents = { 0, 1 }, .count = 2 };
    byte* flesh = calloc(cells, 1);
    for (int i = 0; i < cells; i++) {
        const int x = abs(i / size / size - 16), y = i / size % size, z = abs(i % size - 16);
        flesh[i] = y >= 16 && y < 28 && x <= 8 && z <= 5 ? 1 : y >= 4 && y < 16 && x <= 3 && z <= 3 ? 2 : 0;
    }
    byte* cloth = zox_tst_cd_cloth(&body, flesh);
    byte* again = zox_tst_cd_cloth(&body, flesh);
    int in = 0, least = size, most = 0;
    for (int y = 6; y < 27; y++) {
        int low = size, high = 0;
        for (int i = 0; i < cells; i++) {
            if (i / size % size == y && cloth[i]) {
                in += flesh[i] != 0;
                low = int_min(low, i / size / size);
                high = int_max(high, i / size / size);
            }
        }
        least = int_min(least, high - low);
        most = int_max(most, high - low);
    }
    zox_log("[tst] cloth_drape: from [%i] to [%i] wide, [%i] cells of it in the boxes", least, most, in);
    zox_tst_check(!in, "[%i] cells of it are in the boxes", in);
    zox_tst_check(least >= 16 && most <= 22, "it's [%i] to [%i] wide, not as the wide box all the way down", least, most);
    zox_tst_check(!memcmp(cloth, again, cells), "the same again isn't the same");
    for (byte fours = 1; fours < 10; fours += 4) {
        const int wrong = zox_tst_cd_threads(fours);
        zox_tst_check(!wrong, "[%i] threads round it don't meet: [%i]", fours * 4, wrong);
    }
    free(flesh);
    free(cloth);
    free(again);
}

static void zox_tsts_drape(void) {
    zox_tst_add("cloth_drape", zox_tst_cloth_drape_ready, zox_tst_cloth_drape_check, 5);
    zox_tst_set_setup("cloth_drape", NULL, 1);
    zox_tst_set_manual("cloth_drape");
}
