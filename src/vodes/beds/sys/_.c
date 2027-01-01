void zox_systems_beds(ecs* world) {
    zox_system(
        sleep_motion_system,
        zoxp_physics,
        [in] beds.SleepMotion,
        [out] transforms3.Position3D,
        [out] transforms3.Rotation3D,
        [out] ?physics3.Velocity3D,
    );
}