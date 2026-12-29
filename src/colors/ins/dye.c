// an owner's (a realm's) dyes (Dye), its children: one a rarity (rarity_tag), what cloth is coloured with
//  - each a hue of its theme's own (its vivid harmonies'), the rarer the more vivid (rarity_ramp): the commonest dull and
//    near bare cloth's colour, the rarest deep and clear
const float dye_lightness[5] = { 0.6f, 0.52f, 0.47f, 0.45f, 0.47f };
const float dye_chroma[5] = { 0.2f, 0.4f, 0.55f, 0.65f, 0.75f };

// dyes: gives each, the commonest first, for its game to name; 0 made with no theme
byte spawn_dyes(ecs* world, entity owner, entity dyes[5]) {
    if (!find_color_theme(world, owner)) {
        return 0;
    }
    float hues[5];
    for (byte h = 0; h < 5; h++) {      // (all but the neutral)
        const entity from = find_color_entity(world, owner, color_harmony_tag(world, h), zox_id(ColorMid), zox_id(ColorVivid));
        hues[h] = zox_getv(from, ColorLCH).z;
    }
    float3 lchs[5];
    rarity_ramp(hues, dye_lightness, dye_chroma, lchs);
    for (byte r = 0; r < 5; r++) {
        zox_instance(prefab_color);
        zox_add(e, Dye);
        zox_add_id(e, rarity_tag(r));
        zox_setv(e, Color, color_rgb_to_color(oklch_to_color_rgb(lchs[r])));
        zox_setv(e, ColorLCH, lchs[r]);
        zox_setv(e, ColorTemperature, oklch_temperature(lchs[r]));
        zox_set_parent(world, e, owner);
        dyes[r] = e;
    }
    return 5;
}

// the owner's dye of a rarity (0 the commonest to 4), else 0
entity find_dye(ecs* world, entity owner, byte rarity) {
    entity found = 0;
    iter it = zox_children(world, owner);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            found = zox_has(e, Dye) && zox_has_id(e, rarity_tag(rarity)) ? e : found;
        }
    }
    return found;
}
