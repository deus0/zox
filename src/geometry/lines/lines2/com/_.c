zox_tag(Line2D);
zox_tag(ElementLine2D);
zoxc(LineData2D, float4);

// 2D lines' material, an entity (restored with the rest), its uniform locations a component on it
typedef struct {
    gint position;
    gint color;
    gint depth;
    gint camera_matrix;
} MaterialLine2D;
zoxc_custom(MaterialLine2D);

void zox_components_lines2(ecs* world) {
    zoxd_tag(Line2D);
    zoxd_tag(ElementLine2D);
    zoxd(LineData2D);
    zoxd(MaterialLine2D);
}
