// tst: list_fit_hidden, a ListFit list is as high as its shown children need and lays them out in ChildIndex order
//  - 40, 20 and 30 high, the middle one hidden (ListHidden), their ChildIndex the other way round to how they're made
//  - the hidden one leaves no gap and isn't moved, a centred list leaves their x alone
//  - run: bash bsh/tst.sh list_fit_hidden
static void zox_tst_list_fit_check(ecs* world) {
    const entity list = zox_new();
    zox_setv(list, LayoutSize, ((int2) { 100, 0 }));
    zox_setv(list, ListPadding, ((byte2) { 0, 6 }));
    zox_setv(list, ListMargins, ((byte2) { 0, 4 }));
    zox_setv(list, ListStart, 0);
    zox_setv(list, ListAlignment, zox_alignment_centre);
    zox_add(list, ListFit);
    zox_add(list, ListPositionUpdate);
    const int heights[3] = { 40, 20, 30 };
    // margins 4 * 2 + 40 + 30 + a padding of 6 = 84, its top 42: the last made at 42 - 4 - 15, the first 15 + 6 + 20 under it
    const int at[3] = { -18, 7, 23 };
    entity children[3];
    for (byte i = 0; i < 3; i++) {
        children[i] = zox_new();
        zox_set_parent(world, children[i], list);
        zox_setv(children[i], LayoutSize, ((int2) { 60, heights[i] }));
        zox_setv(children[i], LayoutPosition, ((int2) { 7, 7 }));
        zox_setv(children[i], ChildIndex, 2 - i);
    }
    zox_add(children[1], ListHidden);
    zox_run(world, zox_id(list_system));
    const int2 size = zox_getv(list, LayoutSize);
    zox_tst_check(size.x == 100 && size.y == 84, "the list is [%ix%i], not [100x84]", size.x, size.y);
    for (byte i = 0; i < 3; i++) {
        const int2 position = zox_getv(children[i], LayoutPosition);
        zox_tst_check(position.x == 7 && position.y == at[i], "child [%i], [%i] high, is at [%i, %i], not [7, %i]", i, heights[i],
            position.x, position.y, at[i]);
    }
    zox_delete(list);
}
