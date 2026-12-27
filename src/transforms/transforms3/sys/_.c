#include "euler_override.c"
#include "euler_limit_x.c"
#include "euler_limit_z.c"
#include "transform_matrix.c"
#include "transform_matrix_scale.c"
#include "shadow.c"
#include "root_place.c"

void zox_systems_transforms3(ecs *world) {
    // main thread: a query by depth goes on one (doc/engine/systems.md)
    zox_system_1(
        root_place3_system,
        zoxp_hierarchy,
        [in] ?transforms3.LocalPosition3D,
        [in] ?transforms3.LocalRotation3D,
        [in] ?transforms.LocalScale1,
        [in] ?transforms3.LocalScale3,
        [in] transforms3.Position3D(cascade ChildOf),
        [in] transforms3.Rotation3D(up ChildOf),
        [in] ?transforms.Scale1(up ChildOf),
        [in] ?transforms3.Scale3(up ChildOf),
        [out] transforms3.Position3D,
        [out] transforms3.Rotation3D,
        [out] ?transforms.Scale1,
        [out] ?transforms3.Scale3,
        [none] ?transforms.IgnoreParentRotation,
        [none] ?transforms.DisableParentScale,
        [none] ?transforms.ElementBillboard,
        [none] !transforms.DisableTransform,
        [none] !transforms.DisableParentTransform
    );
    // TODO: Merge these limits, EulerLimits float4
    // TODO: Put this in a new zoxp_transform_limit phase
    zox_system(
        euler_limit_x_system,
        zoxp_update,
        [in] EulerLimitX,
        [out] Euler
    );
    zox_system(
        euler_limit_z_system,
        zoxp_update,
        [in] EulerLimitZ,
        [out] Euler
    );
    // Transform our euler to quaternion
    zox_system(
        euler_override_system,
        zoxp_update,
        [in] Euler,
        [out] Rotation3D,
        [none] EulerOverride
    );
    // NOTE: No Scales
    zox_system(
        transform_matrix_system,
        zoxp_matrices,
        [in] Position3D,
        [in] Rotation3D,
        [out] transforms.TransformMatrix,
        [none] !transforms.Scale1,
        [none] !transforms3.Scale3,
        [none] !transforms.DisableTransform
    );
    // Scale1
    zox_system(
        transform_matrix_scale_system,
        zoxp_matrices,
        [in] Position3D,
        [in] Rotation3D,
        [in] transforms.Scale1,
        [out] transforms.TransformMatrix,
        [none] !transforms.DisableTransform,
        [none] !transforms3.Scale3,
    );
    zox_system(
        transform_matrix_scale3_system,
        zoxp_matrices,
        [in] Position3D,
        [in] Rotation3D,
        [in] transforms3.Scale3,
        [out] transforms.TransformMatrix,
        [none] !transforms.DisableTransform
    );
}

