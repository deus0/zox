#include "mesh.c"
#include "render.c"
#include "raycast.c"

void zox_systems_canvas3(ecs *world) {
    zox_render3_system(
        2,
        canvas3_render_system,
        [none] layouts.Canvas3,
        [none] !core.Invisible,
    );
    zox_system(
        layout3_mesh_begin_system,
        zoxp_initialize,
        [in] layouts.LayoutSize,
        [in] layouts.MeshAlignment,
        [out] rendering.MeshVertices,
        [none] core.Initialize,
        [none] !texts.TextGlyphMap,     // a quad a letter (texts' text_glyph_map_system)
    );
    zox_system(
        layout3_mesh_update_system,
        zoxp_update,
        [in] layouts.LayoutSize,
        [in] layouts.MeshAlignment,
        [out] rendering.MeshVertices,
        [none] layouts.LayoutSizeUpdate,
        [none] !core.Initialize,
        [none] !texts.TextGlyphMap,
    );
    zox_filter(
        ui3_raycast_elements,
        [in] transforms.TransformMatrix,
        [in] layouts.LayoutSize,
        [none] layouts.Canvas3
    );
    // by the canvases' matrices, made after it (zoxp_matrices)
    // main thread: the placing's main thread run (zoxp_hierarchy), a ray reads this frame's placed hand and canvas matrices
    zox_system_ctx_1(
        ui3_raycast_system,
        zoxp_hierarchy,
        ui3_raycast_elements,
        [out] inputs.ZevicePointerPosition,
        [none] inputs.ZevicePointer
    );
}
