// tst: item_place_asked, a block item's press on a worker plans its place and its user's skeleton swings to it at the merge
//  - aimed at ground in range: where it goes is kept (ItemPlaceAim), a place swing at the ray's hit
//  - out of range, or none left: nothing's planned, nobody swings
//  - run: bash bsh/tst.sh item_place_asked
static void zox_tst_item_place_asked_check(ecs* world) {
    const entity realm = zox_new(), terrain = zox_new(), chunk = zox_new(), block = zox_new();
    zox_set_parent(world, terrain, realm);
    zox_set_parent(world, chunk, terrain);
    zox_setv(chunk, NodeDepth, 3);
    zox_setv(chunk, ChunkPosition, int3_zero);
    zox_set(chunk, VoxelNodeQueue, { 0 });
    zox_add(block, Block);
    const entity user = zox_new(), skeleton = zox_new(), item = zox_new();
    zox_add(skeleton, Skeleton);
    zox_setv(skeleton, SwingStart, 0.0);
    zox_setv(skeleton, SwingKind, zox_swing_cut);
    zox_link(world, user, SkeletonLink, skeleton);
    zox_setv(user, RaycastRange, 4);
    const float3 hit = { 1.5f, 2, 3.5f };
    const RaycastVoxelData ray = { .chunk_last = chunk, .positionl_last = { 1, 2, 3 }, .hit = hit, .normal = { 0, 1, 0 },
        .distance = 5, .result = rayhit_terrain };
    zox_set_ptr(user, RaycastVoxelData, ray);
    zox_add(item, Item);
    zox_add(item, ItemBlock);
    zox_setv(item, Activate, zox_dirty_active);
    zox_setv(item, Quantity, 1);
    zox_setv(item, SwingTime, 0.5f);
    zox_set_link(world, item, BlockLink, block);
    zox_set_parent_non_fragment(world, item, user);

    zox_tst_animation_run_at(world, zox_id(item_activate_system), 100.0);
    zox_tst_check(!zox_has(item, ItemPlaceAim) && !zox_getv(skeleton, SwingStart), "aimed out of range, it placed");
    zox_getm(user, RaycastVoxelData)->distance = 2;
    zox_setv(item, Quantity, 0);
    zox_tst_animation_run_at(world, zox_id(item_activate_system), 101.0);
    zox_tst_check(!zox_has(item, ItemPlaceAim) && !zox_getv(skeleton, SwingStart), "with none left, it placed");
    zox_setv(item, Quantity, 1);
    zox_tst_animation_run_at(world, zox_id(item_activate_system), 102.0);
    const BlockPlace place = zox_has(item, ItemPlaceAim) ? zox_getv(item, ItemPlaceAim) : (BlockPlace) { 0 };
    zox_tst_check(place.value == block && place.terrain == terrain && place.realm == realm && int3_equals(place.base, (int3) { 1, 2, 3 }),
        "its place was planned at [%i %i %i]", place.base.x, place.base.y, place.base.z);
    zox_tst_check(!zox_has(item, ItemSwingAsked), "the swing ask was not answered at the merge");
    zox_tst_check(zox_getv(skeleton, SwingAction) == item && zox_getv(skeleton, SwingKind) == zox_swing_place &&
        float3_equals(zox_getv(skeleton, SwingTarget), hit), "the swing is of kind [%i], not a place one at the ray's hit",
        zox_getv(skeleton, SwingKind));
    zox_delete(item);
    zox_delete(user);
    zox_delete(skeleton);
    zox_delete(block);
    zox_delete(realm);
}
