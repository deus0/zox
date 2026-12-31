void zox_systems_gravity(ecs* world) {
    zox_system(
        terrain_gravity_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [out] physics3.Gravity3D,
        [none] gravities.TerrainGravity
    );
    zox_system(
        gravity_upright_system,
        zoxp_update,
        [in] physics3.Gravity3D,
        [out] transforms3.Rotation3D,
        [none] gravities.TerrainGravity,
        [none] !physics3.Balanced,          // those right themselves by a torque (balance3_system)
        [none] !physics.DisableMovement     // laid on a bed (beds), held by something else
    );
}