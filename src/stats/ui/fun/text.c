// stat names and numbers, one place: the tooltip text written with snprintf into the
// caller's room (its real size), so a long name or a big number truncates safely
uint stat_tooltip_text(ecs* world, char* text, uint size, const char* name, entity stat) {
    if (size == 0) {
        return 0;
    }
    if (zox_has(stat, StatLevel)) {
        return snprintf(text, size, "[%s] lvl %i [%i/%i]\n", name,
            (int) zox_getv(stat, StatValue),
            (int) zox_getv(stat, ExperienceValue),
            (int) zox_getv(stat, ExperienceMax));
    } else if (zox_has(stat, StatState)) {
        return snprintf(text, size, "[%s] [%i/%i]\n", name,
            (int) zox_getv(stat, StatValue),
            (int) zox_getv(stat, StatValueMax));
    } else if (zox_has(stat, StatRegen) ||
        zox_has(stat, StatAttribute) ||
        zox_has(stat, StatCurrency))
    {
        return snprintf(text, size, "[%s] [%i]\n", name,
            (int) zox_getv(stat, StatValue));
    }
    return snprintf(text, size, "[%s]\n", name);
}
