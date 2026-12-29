// what's carried on its player's actionbar: the bar dims and a slot of its own shows beside it, its price on a tag. Not there with nothing carried
#define carry_dim ((color) { 0, 0, 0, 150 })
#define carry_tag_fill ((color) { 226, 204, 150, 255 })
#define carry_tag_outline ((color) { 90, 66, 30, 255 })
#define carry_tag_font ((color) { 50, 34, 12, 255 })

// a child of the actionbar over all it has
static entity spawn_carry_ui(ecs* world, entity bar, entity parent, float2 anchor, int2 position, int2 size, color fill, color outline, byte layers) {
    const entity e = spawn_uic(world, prefab_element_frame, parent, anchor, position, size, size, fill, outline);
    zox_setv(e, Layer, zox_getv(bar, Layer) + layers);
    zox_add(e, CarrySlot);
    return e;
}

// its actionbar, what it showed of something carried gone; 0 without one
static entity carry_slot_hide(ecs* world, entity character) {
    const entity player = zox_get_link(world, character, PlayerLink), canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
    const entity bar = zox_valid(canvas) ? ui_open_child_by_id(world, canvas, zox_id(MenuActions)) : 0;
    if (!zox_valid(bar)) {
        return 0;
    }
    zox_each_child(world, bar, zox_id(CarrySlot), old) {
        zox_delete(old);
    }
    return bar;
}

void carry_slot_show(ecs* world, entity character) {
    const entity bar = carry_slot_hide(world, character);
    if (!bar) {
        return;
    }
    const entity ware = zox_get_link(world, character, CarryLink);
    if (!zox_valid(ware)) {
        return;
    }
    const int2 size = zox_getv(bar, LayoutSize);
    const int slot = (default_frame_size / 4) * ui_scale, icon = (default_icon_size / 4) * ui_scale, tag = 7 * ui_scale;
    const byte font = 5 * ui_scale;
    spawn_carry_ui(world, bar, bar, float2_half, int2_zero, size, carry_dim, carry_dim, 8);
    const entity3 e = spawn_frame(world, prefab_frame, prefab_icon, prefab_label2, bar, (int2) { (size.x + slot) / 2 + 2 * ui_scale, 0 },
        int2_single(slot), int2_single(icon), font, 0);
    zox_add(e.x, CarrySlot);
    zox_add(e.y, DataUI);
    zox_add(e.y, DataDirty);
    zox_set_link(world, e.y, DataLink, zox_get_link(world, ware, ItemLink));
    char text[32];
    const byte count = zox_getv(ware, Quantity);
    if (count > 1) {
        snprintf(text, sizeof(text), "x%i", count);
        set_entity_text(world, e.z, text);
    }
    coins_text(ware_price(world, ware), text, sizeof(text));
    const int2 tag_size = { (int) strlen(text) * font + 10 * ui_scale, tag + 4 * ui_scale };
    const entity price = spawn_carry_ui(world, bar, e.x, (float2) { 0.5f, 1 }, (int2) { 0, tag_size.y / 2 + ui_scale }, tag_size, carry_tag_fill,
        carry_tag_outline, 9);
    const entity said = spawn_text(world, prefab_label2, price, int2_zero, float2_half, font, zox_alignment_centre, byte2_single(ui_scale), text,
        carry_tag_font, carry_tag_font);
    zox_setv(said, Layer, zox_getv(bar, Layer) + 10);
}
