// tst: wear_hang, cloth under the hips cut into pieces that hang, each a chain of bones (models/wear's hang node)
//  - a box of cloth round hips and under them: each cell under their middle is of a bone, in its box, and every bone has some. Those of the hips stay theirs
//  - one piece's bones are one under the other, and its box's ends meet the next one's
//  - run: bash bsh/tst.sh wear_hang
#define zox_tst_wh_size 24
#define zox_tst_wh_hips 14      // their lowest row
#define zox_tst_wh_top 16       // half way up them, what's under it hangs

static byte zox_tst_wear_hang_ready(ecs* world) {
    return 1;
}

static void zox_tst_wear_hang_check(ecs* world) {
    const int size = zox_tst_wh_size, cells = size * size * size;
    const entity vox = spawn_vox_unmeshed(world, 0, "tst hips", 5), model = spawn_vox_unmeshed(world, 0, "tst cloth", 5);
    zox_setm(vox, ChunkSize, ((int3) { 10, 4, 6 }));
    zox_add(model, WearHangs);
    const wear_body body = { .voxes = { vox }, .at = { { 7, zox_tst_wh_hips, 9 } }, .heights = { 4 }, .depths = { 5 }, .slots = { zox_slot_hips }, .count = 1 };
    wear_grid g = { .body = &body, .voxels = calloc(cells, 1), .parts = calloc(cells, 1), .size = int3_single(size), .hang_pieces = 4, .hang_bones = 3 };
    int3 p;
    for (p.x = 5; p.x < 19; p.x++)
    for (p.y = 2; p.y < 18; p.y++)
    for (p.z = 7; p.z < 17; p.z++) {
        g.voxels[wear_at(&g, p)] = p.x == 5 || p.z == 7 || p.x == 18 || p.z == 16;
        g.parts[wear_at(&g, p)] = g.voxels[wear_at(&g, p)];
    }
    wear_hang(world, &g, model);
    const WearHangs* hangs = zox_get(model, WearHangs);
    zox_tst_check(hangs->length == 12, "[%i] bones of 12", hangs->length);
    int counts[13] = { 0 }, wrong = 0, out = 0;
    for (p.x = 0; p.x < size && hangs->length == 12; p.x++)
    for (p.y = 0; p.y < size; p.y++)
    for (p.z = 0; p.z < size; p.z++) {
        const int part = g.parts[wear_at(&g, p)];
        wrong += g.voxels[wear_at(&g, p)] && (part > 1) != (p.y < zox_tst_wh_top);
        if (part > 1 && part <= 13) {
            const wear_hang_box* box = &hangs->value[part - 2];
            counts[part - 2]++;
            out += p.x < box->low.x || p.y < box->low.y || p.z < box->low.z || p.x >= box->high.x || p.y >= box->high.y || p.z >= box->high.z;
        }
    }
    zox_tst_check(!wrong && !out, "[%i] cells are of the wrong part and [%i] out of their box", wrong, out);
    for (int i = 0; i < hangs->length && hangs->length == 12; i++) {
        const wear_hang_box* box = &hangs->value[i];
        zox_tst_check(counts[i] > 0, "bone [%i] has no cells", i);
        zox_tst_check(box->on == (i % 3 != 0), "bone [%i] hangs on the wrong one", i);
        zox_tst_check(box->high.y == (box->on ? hangs->value[i - 1].low.y : zox_tst_wh_top), "bone [%i] begins at [%i]", i, box->high.y);
    }
    free(g.voxels);
    free(g.parts);
    zox_delete(model);
    zox_delete(vox);
}
