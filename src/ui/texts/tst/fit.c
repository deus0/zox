// tst: text_fit_width, a TextFit text's font is its full size, less when the text is wider than its TextFitWidth, 4 at least
//  - its parent (TextFitParent) is sized to it, dirtied (LayoutSizeDirty) only when that changed its size
//  - grown, grown past the least font, then short again
//  - run: bash bsh/tst.sh text_fit_width
static void zox_tst_text_fit_width_check(ecs* world) {
    // font 10 with a padding of 3 and 2: a letter is a font wide, 36 holds 30 of letters
    const struct { const char* text; byte font; int2 size; byte dirty; } steps[] = {
        { "abc", 10, { 36, 14 }, 1 },
        { "xyz", 10, { 36, 14 }, 0 },
        { "abcdef", 5, { 36, 9 }, 1 },
        { "abcdefghij", 4, { 46, 8 }, 1 },
        { "ab", 10, { 26, 14 }, 1 },
    };
    const entity parent = zox_new();
    zox_setv(parent, LayoutSize, ((int2) { 1, 1 }));
    const entity e = zox_new();
    zox_set_parent(world, e, parent);
    zox_add(e, TextFit);
    zox_add(e, TextFitParent);
    zox_setv(e, TextPadding, ((byte2) { 3, 2 }));
    zox_setv(e, TextFitFontSize, 10);
    zox_setv(e, TextFitWidth, 36);
    zox_setv(e, TextFontSize, 10);
    zox_add(e, TextData);
    for (byte i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) {
        set_zext(zox_getm(e, TextData), steps[i].text);
        zox_remove(parent, LayoutSizeDirty);
        zox_run(world, zox_id(text_fit_system));
        const byte font = zox_getv(e, TextFontSize), dirty = zox_has(parent, LayoutSizeDirty);
        const int2 size = zox_getv(parent, LayoutSize);
        zox_tst_check(font == steps[i].font, "[%s] has a font of [%i], not [%i]", steps[i].text, font, steps[i].font);
        zox_tst_check(int2_equals(size, steps[i].size) && dirty == steps[i].dirty, "[%s]'s parent is [%ix%i] dirtied [%i], not [%ix%i] [%i]",
            steps[i].text, size.x, size.y, dirty, steps[i].size.x, steps[i].size.y, steps[i].dirty);
    }
    zox_delete(parent);
}
