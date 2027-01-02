// NOTE: Updates previous zigels to new data
// TODO: Can we move this to Glyphs instead of working at Text
// NOTE: Needs to run on end, a frame after glyph_spawn_system shrinks the children
void text_update_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TextData);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TextData, text);
        if (!text->length) {
            continue;
        }
        const uint glyphs_count = calculate_total_zigels(text->value, text->length);
        iter it2 = zox_children(world, e);
        while (zox_children_next(it2)) {
            for (int j = 0; j < it2.count; j++) {
                entity e2 = it2.entities[j];
#ifdef zox_safety_checks
                if (!zox_valid(e2)) {
                    continue;
                }
                if (!zox_has(e2, GlyphIndex)) {
                    zox_loge("Glyph [%s] does not have [GlyphIndex]",
                        zox_get_name(e2));
                    continue;
                }
                if (!zox_has(e2, DataIndex)) {
                    zox_loge("Glyph [%s] does not have [DataIndex]",
                        zox_get_name(e2));
                    continue;
                }
#endif
                // NOTE: glyphs aren't iterated in order, so use their index (same as texts_position_system)
                if (!zox_has(e2, ChildIndex)) {
                    continue;
                }
                const uint child_index = zox_getv(e2, ChildIndex);
                // glyph is past the end, glyph_spawn_system is shrinking it away
                if (child_index >= glyphs_count) {
                    continue;
                }
                DataIndex* data_index = zox_getm(e2, DataIndex);
                uint new_data_index = child_index_to_text_array_index(
                    text->value,
                    text->length,
                    child_index);
                data_index->value = new_data_index;
                GlyphIndex* zigel_index = zox_getm(e2, GlyphIndex);
                byte new_index = text->value[new_data_index];
                if (zigel_index->value != new_index) {
                    zigel_index->value = new_index;
                    texture_generate(world, e2);
                    if (dbg_log) {
                        zox_log("+ Text [%s]:[%i] New [%i] Old [%i]",
                            zox_get_name(e),
                            j,
                            new_index,
                            zigel_index->value);
                    }
                }
            }
        }
        // zox_log("+ updating text [%s]", zox_get_name(e))
    }
    zox_sys_on_end();
} zoxd_system(text_update_system);
