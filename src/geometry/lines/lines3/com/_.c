zox_tag(Line3D);
zoxc(LineData3D, float6);
zox_tag(CubeLines);
zox_tag(BoundsDebugger);
zoxc_byte(DebugCubeLines);
zox_tag(DebugCubeCorner);
zoxc_float(DebugCubeShrink);
zox_tag(QuadLines);
zoxc_float(QuadLineSize);
zoxc_float(CubeLineExtrude);
zoxc_float(CubeLineShrink);
zoxc_byte(CubeLineSides);
typedef struct {
    color lines;
    color x, z;     // the lines along x and z through the world's middle
} ground_grid;
zoxc(GroundGrid, ground_grid);

typedef struct {
    gint position;
    gint color;
    gint camera_matrix;
} MaterialLine3D;
zoxc_custom(MaterialLine3D);

typedef struct {
    gint t;
    gint start;
    gint end;
    gint color;
    gint camera_matrix;
} MaterialLine3DInstanced;
zoxc_custom(MaterialLine3DInstanced);

typedef struct {
    gint vertex_position;
    gint mvp_matrix;
    gint eye;
    gint zero;
    gint line_color;
    gint x_color;
    gint z_color;
} MaterialGroundGrid;
zoxc_custom(MaterialGroundGrid);

void zox_components_lines3(ecs* world) {
    zoxd_tag(Line3D);
    zoxd_tag(CubeLines);
    zoxd_tag(BoundsDebugger);
    zoxd_tag(DebugCubeCorner);
    zoxd(DebugCubeLines);
    zoxd(LineData3D);
    zoxd_float(DebugCubeShrink);
    zoxd_tag(QuadLines);
    zoxd_float(QuadLineSize);
    zoxd_float(CubeLineExtrude);
    zoxd_float(CubeLineShrink);
    zoxd_byte(CubeLineSides);
    zoxd(GroundGrid);
    zoxd(MaterialLine3D);
    zoxd(MaterialLine3DInstanced);
    zoxd(MaterialGroundGrid);
}
