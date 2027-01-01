zox_tag(ColorPick);     // a material's place in any theme (wood: its harmony, lightness and chroma tags), by its name for what's read from a file
zox_tag(ColorRole);     // what a colour's for on a thing (primary, glow), by its name for what's read from a file (ins/role.c)
zox_tag(ColorFirst);    // a role that's the thing's own first colour of its theme's scheme, or its second, or its third
zox_tag(ColorSecond);
zox_tag(ColorThird);
zox_tag(ColorGlowing);  // a light: bright, as vivid as its hue can be, and clear of what its realm's things are mostly of
zoxc_float(ColorTurn);  // a realm's light: how far round the wheel from the realm's own hue, in degrees
zoxc_float(ColorPull);  // how far a role's goes from what it was designed to its theme's, 1 all the way
zoxc_float(ColorVary);  // how much each thing's own is off that
zox_tag(Dye);           // a realm's colour for cloth, one a rarity (ins/dye.c)
zox_tag(GenerateDyes);  // a realm's dyes to make, from its theme: its work
zoxc_color(Color);
zoxc_color(SecondaryColor);
zoxc_color(TertiaryColor);        // a third, its second's partner (a triad)
zoxc_color_rgb(ColorRGB);
zoxc_color_rgb(SecondaryColorRGB);
zoxc_color_rgb(FogColor);
zoxc_arrayd(Colors, color)
zoxc_arrayd(ColorRGBs, color_rgb)
zoxc_arrayd(ColorGlows, byte)    // a palette colour's glow (ColorRGBs' index), 0 none; shorter or empty: none
// colour themes (ins/color.c): an owner's (a realm's) theme, a child, its colours its children, each a harmony, a
//  lightness and a chroma tag; art finds a colour by its tags, made from the theme's seed
zox_tag(ColorTheme);
zox_tag(GenerateTheme);         // a realm's theme to make: its work
zox_tag(ColorEntity);
zoxc_float3(ColorLCH);          // its OKLCH: lightness 0 to 1, chroma 0 to ~0.37, hue degrees (fun/oklch.c)
zoxc_float(ColorTemperature);   // -1 cool, 1 warm, 0 grey: to pick by
// a colour's relations in its theme (linked as made): its shade and highlight, its other chroma, its base's
zox_tag(ColorDarkerLink);       // the same harmony and chroma, a lightness down (none from dark)
zox_tag(ColorLighterLink);      // a lightness up (none from light)
zox_tag(ColorChromaLink);       // its muted or vivid twin
zox_tag(ColorBaseLink);         // the base's of its lightness and chroma (a base's itself)
zox_tag(ColorMatchLinks);       // the colours it goes with: vivid, across the wheel, another lightness (link_theme_matches)
// a theme's scheme (link_theme_scheme): what its things are mostly of, what goes beside that, and what stands out
zox_tag(ColorFirstLinks);
zox_tag(ColorSecondLinks);
zox_tag(ColorThirdLinks);
// harmony: its hue from the theme's base hue
zox_tag(ColorBase);
zox_tag(ColorAnalogous);        // near it (30)
zox_tag(ColorComplement);       // across (180)
zox_tag(ColorSplit);            // either side of across (150, 210)
zox_tag(ColorTriadic);          // a third round (120, 240)
zox_tag(ColorNeutral);          // almost grey, its base's hue a tint
// lightness: dark leans cool, light warm (hue shifted, as painters' ramps)
zox_tag(ColorDark);
zox_tag(ColorMid);
zox_tag(ColorLight);
// chroma
zox_tag(ColorMuted);
zox_tag(ColorVivid);

static void zox_components_colors_com(ecs* world) {
    zoxd_tag(ColorPick);
    zoxd_tag(ColorRole);
    zoxd_tag(ColorFirst);
    zoxd_tag(ColorSecond);
    zoxd_tag(ColorThird);
    zoxd_tag(ColorGlowing);
    zoxd_float(ColorTurn);
    zoxd_float(ColorPull);
    zoxd_float(ColorVary);
    zoxd_tag(Dye);
    zoxd_tag_event(GenerateDyes);
    zoxd_color(Color);
    zoxd_color(SecondaryColor);
    zoxd_color(TertiaryColor);
    zoxd_color_rgb(ColorRGB);
    zoxd_color_rgb(SecondaryColorRGB);
    zoxd_color_rgb(FogColor);
    zoxd_arrayd(ColorRGBs);
    zoxd_arrayd(ColorGlows);
    zoxd_arrayd(Colors);
    zoxd_tag(ColorTheme);
    zoxd_tag_event(GenerateTheme);
    zoxd_tag(ColorEntity);
    zoxd_float3(ColorLCH);
    zoxd_float(ColorTemperature);
    zoxd_nf_link(ColorDarkerLink);
    zoxd_nf_link(ColorLighterLink);
    zoxd_nf_link(ColorChromaLink);
    zoxd_nf_link(ColorBaseLink);
    zoxd_nf_links(ColorMatchLinks);
    zoxd_nf_links(ColorFirstLinks);
    zoxd_nf_links(ColorSecondLinks);
    zoxd_nf_links(ColorThirdLinks);
    zoxd_tag(ColorBase);
    zoxd_tag(ColorAnalogous);
    zoxd_tag(ColorComplement);
    zoxd_tag(ColorSplit);
    zoxd_tag(ColorTriadic);
    zoxd_tag(ColorNeutral);
    zoxd_tag(ColorDark);
    zoxd_tag(ColorMid);
    zoxd_tag(ColorLight);
    zoxd_tag(ColorMuted);
    zoxd_tag(ColorVivid);
}
