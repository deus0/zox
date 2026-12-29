// a ware's name and price over it, facing who looks, fading in
#define ware_label_fill ((color) { 0, 0, 0, 155 })
#define ware_label_outline ((color) { 55, 55, 55, 155 })
#define ware_label_font ((color) { 255, 255, 255, 233 })
#define ware_label_scale 0.7f
#define ware_label_out 0.6f    // blocks it's nearer who looks than the ware: before its shelf, not in the board over it. Not over half the way
#define ware_label_fade 0.2f   // seconds

entity spawn_ware_label(ecs* world, entity ware, entity user) {
    char text[96];
    ware_price_text(world, ware, text, sizeof(text));
    const entity2 label = spawn_label3(world, text, text3D_resolution, ware_label_fill, ware_label_outline, ware_label_font,
        ware_label_font, zox_ui_scale3 * ware_label_scale, ware, overhead_name, prefab_text3_mapped);
    zox_setv(label.y, OutlineThickness, 1);
    const float3 at = zox_getv(ware, Position3D), from = zox_getv(user, Position3D);
    const float3 to = { from.x - at.x, 0, from.z - at.z };
    const float out = ware_label_out * zox_getv(zox_get_link(world, user, TerrainLink), BlockScale);
    zox_setv(label.x, UITrail, float3_scale(to, fminf(0.5f, out / fmaxf(float3_length(to), 0.01f))));
    zox_setv(label.x, Alpha, 0);
    zox_lerp_float_ins(label.x, Alpha, 0, 1, ware_label_fade);
    return label.x;
}
