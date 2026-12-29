#include "scale1.c"
#include "scale2.c"
#include "root_place.c"

// main thread: a query by depth goes on one (doc/engine/systems.md)
void zox_systems_transforms2(ecs* world) {
    zox_system_1(
        root_place2_system,
        zoxp_hierarchy,
        [in] ?transforms2.LocalPosition2,
        [in] ?transforms2.LocalRotation2,
        [in] ?transforms.LocalScale1,
        [in] ?transforms2.LocalScale2,
        [in] transforms2.Position2(cascade ChildOf),
        [in] ?transforms2.Rotation2(up ChildOf),
        [in] ?transforms.Scale1(up ChildOf),
        [in] ?transforms2.Scale2(up ChildOf),
        [out] transforms2.Position2,
        [out] ?transforms2.Rotation2,
        [out] ?transforms.Scale1,
        [out] ?transforms2.Scale2,
        [none] !transforms.DisableTransform,
        [none] !transforms.DisableParentTransform,
        [none] !transforms3.Position3D
    );
    // main thread: the placing's main thread run (zoxp_hierarchy), it reads this frame's placed parents
    zox_system_1(
        root_lines2_system,
        zoxp_hierarchy,
        [in] transforms2.LocalLinePoints2,
        [in] transforms2.Position2(up ChildOf),
        [in] ?transforms2.Rotation2(up ChildOf),
        [in] ?transforms.Scale1(up ChildOf),
        [in] ?transforms2.Scale2(up ChildOf),
        [out] transforms2.LinePoints2,
        [none] !transforms.DisableTransform
    );
    // TODO: Add Rottions to these
    zox_system(
        transform2_scale1_system,
        zoxp_matrices,
        [in] transforms2.Position2,
        [in] transforms.Scale1,
        [out] transforms.TransformMatrix,
        [none] !transforms2.Rotation2,
        [none] !transforms2.Scale2,
        [none] !transforms.DisableTransform
    );
    zox_system(
        transform2_rotation2_scale1_system,
        zoxp_matrices,
        [in] transforms2.Position2,
        [in] transforms2.Rotation2,
        [in] transforms.Scale1,
        [out] transforms.TransformMatrix,
        [none] !transforms2.Scale2,
        [none] !transforms.DisableTransform
    );
    zox_system(
        transform2_scale2_system,
        zoxp_matrices,
        [in] transforms2.Position2,
        [in] transforms2.Scale2,
        [out] transforms.TransformMatrix,
        [none] !transforms2.Rotation2,
        [none] !transforms.DisableTransform
    );
    zox_system(
        transform2_rotation2_scale2_system,
        zoxp_matrices,
        [in] transforms2.Position2,
        [in] transforms2.Rotation2,
        [in] transforms2.Scale2,
        [out] transforms.TransformMatrix,
        [none] !transforms.DisableTransform
    );
}

