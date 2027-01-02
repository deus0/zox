#include "spheres.c"

void zox_systems_colliders3(ecs* world) {
    // TODO: split up between response and detect
    zox_filter(
        sphere_colliders,
        [in] transforms3.Position3D,
        [in] SphereRadius,
        [in] colliders.CollisionDisabled,
        [none] SphereCollider
    );
    // after the bodies moved, and a barrier after loose3, which tells touches too (zoxp_contacts). A sphere is told of its own by the
    //  one worker that has it, so what it's told can write that sphere in place; of others it only says (a link, a tag)
    zox_system_ctx(
        sphere_collide_system,
        zoxp_follow,
        sphere_colliders,
        [in] transforms3.Position3D,
        [in] SphereRadius,
        [in] colliders.CollisionDisabled,
        [none] SphereCollider
    );
}
