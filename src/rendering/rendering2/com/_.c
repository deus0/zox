zox_tag(BasicMesh2);
zox_tag(TexturedMesh2);
zoxc_guint(MaterialBlur);
zoxc_guint(MaterialVignette);
zoxc_guint(MaterialTint);
zoxc_guint(MaterialLids);
#include "matrix.c"
#include "textured.c"
zoxc_byte(FlipX);     // its picture is drawn the other way round, left to right
zoxc_byte(PictureFlip);   // the FlipX its picture is drawn with, for one that shows a turn first: it changes with its frame
zoxc_float(PictureScale);   // its picture is this many times its size (Scale1), standing on the same ground: hair and a hat past its body
zoxc_float(PictureDepth);   // how far ahead of the ground (0) its picture is, under 0 behind it: 0.1 without

void zox_components_basics2(ecs* world) {
    zoxd_tag(BasicMesh2);
    zoxd_tag(TexturedMesh2);
    zoxd_guint(MaterialBlur);
    zoxd_guint(MaterialVignette);
    zoxd_guint(MaterialTint);
    zoxd_guint(MaterialLids);
    zoxd(MaterialTextured2D);
    zoxd_byte(FlipX);
    zoxd_byte(PictureFlip);
    zoxd_float(PictureScale);
    zoxd_float(PictureDepth);
    zoxd(attributes_matrixui);
}
