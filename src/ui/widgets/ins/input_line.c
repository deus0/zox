// a line to type in and submit with Enter (TextInputSubmitted), its text from the left, what doesn't fit cut off. x the field,
//  y its text
entity2 spawn_input_line(ecs* world, entity parent, int2 position, int2 size, float2 anchor, byte font_size, byte padding, byte layer) {
    const entity2 field = spawn_button(world, prefab_button, parent, "", position, size, anchor, zox_alignment_left, font_size,
        byte2_single(padding), style_fill(world, zox_id(Button)), style_outline(world, zox_id(Button)),
        style_font(world, zox_id(Button)), style_font_outline(world, zox_id(Button)));
    zox_add(field.x, TextLabel);
    zox_add(field.x, TextInput);
    zox_add(field.x, Mask);
    zox_add(field.x, TextInputSubmit);
    zox_setv(field.x, ClickEvent, &on_click_input_field);
    zox_setv(field.x, Layer, layer);
    zox_setv(field.y, Layer, layer + 1);
    zox_setv(field.y, Anchor, ((float2) { 0, 0.5f }));
    zox_setv(field.y, LayoutPosition, ((int2) { 4, 0 }));
    return field;
}
