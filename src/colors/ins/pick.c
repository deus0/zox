// a game's picks by name (ColorPick), its data: a file says wood, the colour is the theme's it's asked of
entity spawn_color_pick(ecs* world, const char* name, entity harmony, entity lightness, entity chroma) {
    const entity e = zox_new();
    zox_add(e, ColorPick);
    zox_add_id(e, harmony);
    zox_add_id(e, lightness);
    zox_add_id(e, chroma);
    set_ZoxName(world, e, name);
    return e;
}

// the pick called name, 0 if none, all their names in names (NULL to leave out)
entity find_color_pick(ecs* world, const char* name, char* names, int size) {
    entity_array_d* picks = zox_each_collect(world, zox_id(ColorPick));
    entity found = 0;
    int length = 0;
    for (size_t i = 0; i < picks->size; i++) {
        const char* own = zox_get(picks->data[i], ZoxName)->value;
        found = !strcmp(own, name) ? picks->data[i] : found;
        if (names && length < size) {
            length += snprintf(names + length, size - length, "%s%s", i ? ", " : "", own);
        }
    }
    dispose_entity_array_d(picks);
    return found;
}

// pick's tag of a list, 0 if it has none
static entity color_pick_tag(ecs* world, entity pick, entity (*tag)(ecs*, byte), byte count) {
    for (byte i = 0; i < count; i++) {
        if (zox_has_id(pick, tag(world, i))) {
            return tag(world, i);
        }
    }
    return 0;
}

// owner's colour (a realm's) for pick, fallback if it has no theme
color find_pick_color(ecs* world, entity owner, entity pick, color fallback) {
    return find_color(world, owner, color_pick_tag(world, pick, color_harmony_tag, 6),
        color_pick_tag(world, pick, color_lightness_tag, 3), color_pick_tag(world, pick, color_chroma_tag, 2), fallback);
}
