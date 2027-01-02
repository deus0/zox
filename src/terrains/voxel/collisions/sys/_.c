#include "inside.c"
#include "intersect2.c"
#include "probe.c"
#include "debug.c"

void zox_systems_terrain_collisions(ecs* world) {
    zox_system(
        inside_block_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [in] transforms3.Bounds3D,
        [out] blocks.InsideBlock,
        [out] blocks.InsideBlockPosition,
    );
    zox_system(
        terrain_collision_system,
        zoxp_physics,
        [out] transforms3.Rotation3D,
        [in] transforms3.Bounds3D,
        [out] transforms3.Position3D,
        [out] physics3.Velocity3D,
        [out] physics.Grounded,
        [out] ?physics3.Omega3D,
        [out] ?physics.GroundFriction,
        [in] ?colliders.ColliderHole,
        [none] !colliders.NoClip
    );
    // where a body's arms would meet a wall, for its next frame
    zox_system(
        surface_probe_system,
        zoxp_follow,
        [out] handling.SurfaceProbe
    );
    zox_system_1(
        terrain_intersect_debug_system,
        zoxp_spawn,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [in] transforms3.Bounds3D,
    );
    zox_set_enabled(terrain_intersect_debug_system, zox_dbg_intersect);
}
