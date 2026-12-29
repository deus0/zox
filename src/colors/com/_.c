zox_tag(ColorPick);     // a material's place in any theme (wood: its harmony, lightness and chroma tags), by its name for what's read from a file
zox_tag(Dye);           // a realm's colour for cloth, one a rarity (ins/dye.c)
zox_tag(GenerateDyes);  // a realm's dyes to make, from its theme: its work

static void zox_components_colors_com(ecs* world) {
    zoxd_tag(ColorPick);
    zoxd_tag(Dye);
    zoxd_tag_event(GenerateDyes);
}
