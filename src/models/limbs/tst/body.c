// tst: limbs_body, a body taken away leaves nothing behind: before its model is grown (no skeleton yet) and with its skeleton
static void zox_tst_limbs_body_check(ecs* world) {
    const entity model = zox_new();
    for (byte with_skeleton = 0; with_skeleton < 2; with_skeleton++) {
        const entity e = zox_new();
        limbs_body_begin(world, e, model);
        entity skeleton = 0;
        if (with_skeleton) {
            skeleton = spawn_skeleton(world, e);
            zox_remove(e, GenerateLimbBones);
        }
        limbs_body_end(world, e);
        zox_tst_check(!zox_has(e, SkeletonOwner) && !zox_has(e, GenerateLimbBones) && !zox_is_linked_any(world, e, VoxLink) &&
            !zox_is_linked_any(world, e, SkeletonLink), "with a skeleton [%i], its body's left on it", with_skeleton);
        zox_tst_check(!with_skeleton || !zox_valid(skeleton), "its skeleton is still there");
        zox_delete(e);
    }
    zox_delete(model);
}
