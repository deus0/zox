// the line a player types in, under the lines of its log on screen, which leave its row free
static entity spawn_chat_field(ecs* world, entity player, entity canvas) {
    const int font_size = int_max(game_log_font_least, 6 * ui_scale), margin = 8 * ui_scale;
    const byte padding = 4 * ui_scale;
    const int2 size = { int_min(zox_getv(canvas, LayoutSize).x - margin * 2, (chat_text_max + 1) * font_size + padding * 2),
        font_size + padding * 2 };
    const entity2 field = spawn_input_line(world, canvas, (int2) { margin + size.x / 2, chat_field_bottom * ui_scale + size.y / 2 }, size, float2_zero,
        font_size, padding, get_game_overlay_layer() + 1);
    zox_add(field.x, ChatField);
    zox_add(field.x, ChatOpening);
    zox_setv(field.x, TextInputMax, chat_text_max);
    zox_link(world, field.x, PlayerLink, player);
    // a narrow screen's letters get smaller as it fills
    zox_add(field.y, TextFit);
    zox_setv(field.y, TextFitFontSize, font_size);
    zox_setv(field.y, TextFitWidth, size.x - padding * 2);
    return field.x;
}
