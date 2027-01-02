// tst: cloth_shell, a tube of cloth let fall on hips and a leg, an arm hanging where it would be (models/wear's tube_hang, a shell under the hips)
//  - it goes round the arm on its inside, a cell of room between them, and is closed: no way in from beside it to the leg, in any row
//  - run: bash bsh/tst.sh cloth_shell
#define zox_tst_cs_hips 16      // their lowest row

static void zox_tst_cloth_shell_check(ecs* world) {
    const int size = zox_tst_cd_size, cells = size * size * size;
    const wear_body body = { .slots = { zox_slot_hips, zox_slot_lthigh, zox_slot_lforearm }, .parents = { 0, 1, 0 }, .count = 3 };
    byte* flesh = calloc(cells, 1);
    for (int i = 0; i < cells; i++) {
        const int x = i / size / size - 16, y = i / size % size, z = abs(i % size - 16);
        flesh[i] = y >= zox_tst_cs_hips && y < 24 && abs(x) <= 8 && z <= 5 ? 1 : y >= 4 && y < zox_tst_cs_hips && abs(x) <= 3 && z <= 3 ? 2 :
            y >= 6 && y < zox_tst_cs_hips && x >= 7 && x <= 10 && z <= 2 ? 3 : 0;
    }
    byte* cloth = zox_tst_cd_cloth(&body, flesh, zox_tst_cs_hips);
    int by = 0, open = 0;
    int* queue = malloc(size * size * sizeof(int));
    for (int y = 6; y < zox_tst_cs_hips; y++) {
        byte* seen = calloc(size * size, 1);
        int head = 0, tail = 0;
        queue[tail++] = 0;
        seen[0] = 1;
        while (head < tail) {
            const int i = queue[head++], x = i / size, z = i % size;
            open += flesh[(x * size + y) * size + z] == 2;
            for (byte n = 0; n < 9; n++) {
                const int nx = x + n / 3 - 1, nz = z + n % 3 - 1, j = nx * size + nz;
                if (nx < 0 || nz < 0 || nx >= size || nz >= size) {
                    continue;
                }
                if (!seen[j] && !cloth[(nx * size + y) * size + nz]) {
                    seen[j] = 1;
                    queue[tail++] = j;
                }
            }
        }
        for (int i = 0; i < size * size; i++) {
            for (byte n = 0; n < 9 && cloth[(i / size * size + y) * size + i % size]; n++) {
                by += flesh[((i / size + n / 3 - 1) * size + y) * size + i % size + n % 3 - 1] == 3;
            }
        }
        free(seen);
    }
    zox_tst_check(!open, "[%i] cells of the leg can be got to through it", open);
    zox_tst_check(!by, "[%i] of its cells are by the arm", by);
    free(queue);
    free(flesh);
    free(cloth);
}
