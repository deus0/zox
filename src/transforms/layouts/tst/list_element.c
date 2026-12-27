// tst: list_element_align, where list_element_position_system puts an element for each alignment it has,
//  in lists of an odd and of an even width: left x = margins.x - lsize.x/2 + size.x/2, right flips the signs
//  - run: bash bsh/tst.sh list_element_align

static void zox_tst_list_element_check(ecs* world) {
    // an odd width halves down: 101/2 = 50, 99/2 = 49
    const struct { byte alignment; byte2 margins; int2 lsize; int2 size; int at; } cases[] = {
        { zox_alignment_left,   { 7, 0 }, { 101, 0 }, { 11, 0 }, -38 },   // 7 - 50 + 5
        { zox_alignment_left,   { 9, 0 }, { 100, 0 }, { 10, 0 }, -36 },   // 9 - 50 + 5
        { zox_alignment_right,  { 4, 0 }, { 99, 0 },  { 13, 0 }, 39 },    // -4 + 49 - 6
        { zox_alignment_right,  { 6, 0 }, { 102, 0 }, { 8, 0 },  41 },    // -6 + 51 - 4
        { zox_alignment_centre, { 0, 0 }, { 101, 0 }, { 11, 0 }, 999 },   // left where it was
    };
    const byte count = sizeof cases / sizeof cases[0];
    entity parents[5], elements[5];
    for (byte i = 0; i < count; i++) {
        parents[i] = zox_new();
        zox_setv(parents[i], ListAlignment, cases[i].alignment);
        zox_setv(parents[i], ListMargins, cases[i].margins);
        zox_setv(parents[i], LayoutSize, cases[i].lsize);
        elements[i] = zox_new();
        zox_setv(elements[i], LayoutSize, cases[i].size);
        // 999, 9: no case should leave x at 999 unless it's the centre one, which keeps it
        zox_setv(elements[i], LayoutPosition, ((int2) { 999, 9 }));
        zox_add(elements[i], LayoutSizeUpdate);
        zox_set_parent(world, elements[i], parents[i]);
    }
    zox_run(world, zox_id(list_element_position_system));
    for (byte i = 0; i < count; i++) {
        const int2 at = zox_getv(elements[i], LayoutPosition);
        zox_tst_check(at.x == cases[i].at && at.y == 9,
            "alignment [%i] in a [%i] wide list with margins [%i], element [%i] size [%i] is at [%i, %i], not [%i, 9]",
            cases[i].alignment, cases[i].lsize.x, cases[i].margins.x, i, cases[i].size.x, at.x, at.y, cases[i].at);
        zox_delete(elements[i]);
        zox_delete(parents[i]);
    }
}
