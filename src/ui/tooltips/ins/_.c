entity spawn_tooltip(
    ecs *world,
    entity prefab,
    entity canvas,
    entity device,
    entity zevice)
{
    // Sizing
    byte font_size = tooltip_font();
    byte2 padding = tooltip_padding();
    int2 position = (int2) { -2 * ui_scale, -2 * ui_scale };
    // Misc
    entity parent = canvas;
    int layer = max_layers2D - 2;
    byte alignment = zox_alignment_top_right;
    float2 anchor = float2_one;
    // le spawn
    entity e = spawn_label(
        world,
        prefab,
        parent,
        position,
        anchor,
        padding,
        "",
        font_size,
        alignment,
        layer,
        style_fill(world, zox_id(Tooltip)),
        style_outline(world, zox_id(Tooltip)),
        style_font(world, zox_id(Tooltip)),
        style_font_outline(world, zox_id(Tooltip)));
    zox_name("tooltip");
    link_element_style(world, e, zox_id(Tooltip));
    zox_add(e, Invisible);
    zox_setv(e, OutlineThickness, 0);
    if (zox_valid(device)) {
        zox_set_link(world, e, DeviceLink, device);     // a 3D window's has none (shown under its selected ui)
    }
    if (zox_valid(zevice)) {
        zox_set_link(world, e, ZeviceLink, zevice);
    }
    return e;
}
