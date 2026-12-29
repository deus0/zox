// tst: quadtree_wide_values, as octree_wide_values: 1 and 257 are alike in their low byte
void zox_tst_quadtree_wide_values_check(ecs* world) {
    (void) world;
    TstQuad root, copy, moved = { 0 };
    create_TstQuad(&root);
    for (byte i = 0; i < 4; i++) {
        set_TstQuad(&root, 1, (byte2) { i & 1, i >> 1 }, i ? 257 : 1);
    }
    zox_tst_check(sizeof(TstQuad) == 2 * sizeof(void*), "a node is [%i] bytes", (int) sizeof(TstQuad));
    zox_tst_check(!reduce_TstQuad(&root), "a branch of [1] and [257] was reduced");
    clone_TstQuad(&copy, &root);
    move_TstQuad(&moved, &root);
    zox_tst_check(getv_TstQuad(&copy, 1, (byte2) { 0, 0 }) == 1 && getv_TstQuad(&copy, 1, (byte2) { 1, 1 }) == 257,
        "a copy of [1] and [257] reads [%i] and [%i]", getv_TstQuad(&copy, 1, (byte2) { 0, 0 }),
        getv_TstQuad(&copy, 1, (byte2) { 1, 1 }));
    set_TstQuad(&moved, 1, (byte2) { 0, 0 }, 257);
    zox_tst_check(reduce_TstQuad(&moved) && moved.value == 257, "four of [257] reduce to [%i]", moved.value);
    collapse_TstQuad(&copy);
    collapse_TstQuad(&moved);
}
