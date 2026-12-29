// tst: octree_wide_values, a node's value past a byte: 1 and 257 are alike in their low byte, as 0 (air) and 256 are
//  - eight children of a root, by hand: what tells two values apart (reduce, the commonest child) must see all of both
static void zox_tst_octree_wide_children(TstNode* root, ushort first, ushort rest, int firsts) {
    zox_tst_octree_free(root);
    for (int i = 0; i < octree_length; i++) {
        set_TstNode(root, 1, octree_positions[i], i < firsts ? first : rest);
    }
}

void zox_tst_octree_wide_values_check(ecs* world) {
    (void) world;
    zox_tst_check(sizeof(TstNode) == 2 * sizeof(void*), "a node is [%i] bytes", (int) sizeof(TstNode));
    TstNode root = { 0 }, copy, moved = { 0 };
    zox_tst_octree_wide_children(&root, 1, 257, 3);
    zox_tst_check(getv_TstNode(&root, 1, octree_positions[2]) == 1 && getv_TstNode(&root, 1, octree_positions[3]) == 257,
        "set [1] and [257], read [%i] and [%i]", getv_TstNode(&root, 1, octree_positions[2]),
        getv_TstNode(&root, 1, octree_positions[3]));
    zox_tst_check(!reduce_TstNode(&root), "a branch of [1] and [257] was reduced");
    optimize_TstNode(&root);
    zox_tst_check(root.value == 257, "the commonest of three [1] and five [257] is [%i]", root.value);
    zox_tst_check(get_max_value_TstNode(&root) == 257 && is_in_TstNode(&root, 257) && !is_in_TstNode(&root, 256),
        "its most is [%i], [257] in it [%i], [256] [%i]", get_max_value_TstNode(&root), is_in_TstNode(&root, 257),
        is_in_TstNode(&root, 256));
    // a copy and a move of it
    clone_TstNode(&copy, &root);
    move_TstNode(&moved, &root);
    zox_tst_check(copy.value == 257 && getv_TstNode(&copy, 1, octree_positions[2]) == 1 &&
        getv_TstNode(&copy, 1, octree_positions[3]) == 257, "its copy is [%i]", copy.value);
    zox_tst_check(moved.value == 257 && getv_TstNode(&moved, 1, octree_positions[3]) == 257, "moved it is [%i]", moved.value);
    zox_tst_octree_free(&copy);
    zox_tst_octree_free(&moved);
    // 256 isn't air
    zox_tst_octree_wide_children(&root, 0, 256, 6);
    optimize_TstNode(&root);
    zox_tst_check(root.value == 256, "the commonest but air of six [0] and two [256] is [%i]", root.value);
    // all alike it's one node, opened again its children have its value
    zox_tst_octree_wide_children(&root, 257, 257, 0);
    zox_tst_check(reduce_TstNode(&root) && root.value == 257, "eight of [257] reduce to [%i]", root.value);
    open_one_TstNode(&root);
    zox_tst_check(getv_TstNode(&root, 1, octree_positions[7]) == 257, "opened its child is [%i]",
        getv_TstNode(&root, 1, octree_positions[7]));
    zox_tst_octree_free(&root);
}
