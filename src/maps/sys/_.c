#include "spawn.c"
#include "update.c"
#include "view.c"
#include "arrow.c"
#include "move.c"
#include "marker.c"
#include "npc_marker.c"
#include "place_marker.c"
#include "tunk_texture.c"

void zox_systems_maps(ecs* world) {
    zox_system(
        tunk_texture_system,
        zoxp_update,
        [out] textures.TextureData,
        [out] rendering.TextureSize,
        [none] tunks.TunkTexture,
        [none] tunks.GenerateTunkTexture
    );
    zox_system_1(
        map_initialize_system,
        zoxp_spawn,
        [in] maps.MapZoom,
        [in] rendering.Alpha,
        [in] maps.MapPosition,
        [none] maps.Map,
        [none] core.Initialize,
    );
    zox_system(
        map_position_system,
        zoxp_update,
        [out] maps.MapPosition,
        [none] maps.Map,
        // [none] maps.Minimap
    );
    // where its player was placed this frame, the tunks' colours merged. Its MapDrawnAt is read by the markers and arrow in zoxp_update,
    //  a 2D land's tiles change in zoxp_follow
    zox_system(
        map_view_system,
        zoxp_matrices,
        [in] maps.MapBlocksPerTexel,
        [out] maps.MapDrawnAt,
        [out] maps.MapDrawnVersion,
        [out] maps.MapDrawnWhole,
        [out] maps.MapDrawnTime,
        [out] textures.TextureData,
        [out] rendering.TextureSize,
        [none] maps.MapView
    );
    zox_system(
        map_marker_system,
        zoxp_update,
        [in] layouts.LayoutSize,
        [out] layouts.LayoutPosition,
        [out] transforms2.LocalRotation2,
        [none] maps.MapMarker
    );
    zox_filter(npcs, [in] transforms3.Position3D, [none] ai.Npc);
    zox_system_ctx_1(
        map_npc_marker_system,
        zoxp_spawn,
        npcs,
        [in] layouts.LayoutSize,
        [none] maps.MapView
    );
    zox_system(
        map_arrow_system,
        zoxp_update,
        [out] transforms2.LocalRotation2,
        [out] layouts.LayoutPosition,
        [none] maps.MapArrow
    );
}
