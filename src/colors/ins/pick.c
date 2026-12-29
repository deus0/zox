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
