// tst: place_camera_head_system, the first person camera on a skeleton, run by itself on bare entities
//  - a body built without a head: its view bone is the skeleton's root bone, a Bone and nothing else
//    (camera_view_bone); the system leaves its camera alone, it reads no eyes off the bone
//    (head_camera_offset read them blind, it crashed on it, 2026-12-28)
//  - a head with eyes: the camera is put on it
//  - run: bash bsh/tst.sh place_camera_head
static byte zox_tst_place_camera_head_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_place_camera_head_check(ecs* world) {
    const entity camera = zox_new();
    zox_setv(camera, CameraState, zox_camera_state_first_person);
    const entity character = zox_new();
    zox_setv(character, BlockScale, 1.0f);
    zox_set_link(world, character, CameraLink, camera);
    const entity skeleton = zox_new();
    zox_add(skeleton, Skeleton); // what the system's query matches on
    zox_add(skeleton, SkeletonUpdate);
    zox_set_parent(world, skeleton, character);
    const entity head = zox_new();
    zox_add(head, Bone);
    zox_set_parent(world, head, skeleton);
    zox_run(world, zox_id(place_camera_head_system));
    zox_tst_check(!zox_has(camera, LocalPosition3D), "a bare bone got eyes on it");
    zox_tst_check(zox_get_parent(world, camera) != head, "the camera rode a bare bone");
    zox_setv(head, BoneSize, float3_zero);
    zox_setv(head, BoneCentre, float3_zero);
    zox_setv(head, BonePosition, float3_zero);
    zox_run(world, zox_id(place_camera_head_system));
    zox_tst_check(zox_has(camera, LocalPosition3D), "a head with eyes took no camera");
    zox_tst_check(zox_get_parent(world, camera) == head, "the camera isn't on the head");
    zox_delete(camera);
    zox_delete(character); // takes skeleton and head with it, they are its children
}
