#include "com/_.c"
#include "fun/_.c"
#include "sys/follow.c"
#include "sys/trail.c"
#include "sys/billboards.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_motion(ecs* world) {
    zox_module(motion);
    zox_components_motion(world);
#ifdef zox_tests
    zox_tsts_motion();
#endif
    zox_system_1(
        follow_pose_system,
        zoxp_spawn,
        [none] (motion.FollowTargetLink, *)
    );
    zox_system(
        trail_system,
        zoxp_follow,
        [out] UITrail,
        [out] transforms3.Position3D
    );
    zox_filter(
        billboard_cameras,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [none] motion.Viewpoint
    );
    // before they're placed, by the cameras' places so far: drawn, each is turned to its camera as it is then (element3_billboard_turn)
    zox_system_ctx(
        billboard_system,
        zoxp_locals,
        billboard_cameras,
        [in] transforms3.Position3D,
        [out] transforms3.Rotation3D,
        [none] transforms.ElementBillboard,
        [none] !core.Invisible
    );
}
