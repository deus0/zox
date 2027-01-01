// tst: held_rotation, a held item's turn puts its up (+y) along the thumb (-x) and its front (-z) along the fingers (-y)
//  - run: bash bsh/tst.sh held_rotation
static void zox_tst_held_rotation_check(ecs* world) {
    (void) world;
    const float4 turn = held_item_rotation();
    const float epsilon = 0.01f;
    const float3 up = float4_rotate_float3(turn, (float3) { 0, 1, 0 });
    const float3 front = float4_rotate_float3(turn, (float3) { 0, 0, -1 });
    zox_tst_check(zox_tst_maths_error3(up, (float3) { -1, 0, 0 }) < epsilon,
        "the item's up is [%f %f %f], not along the thumb [-1 0 0]", up.x, up.y, up.z);
    zox_tst_check(zox_tst_maths_error3(front, (float3) { 0, -1, 0 }) < epsilon,
        "the item's front is [%f %f %f], not along the fingers [0 -1 0]", front.x, front.y, front.z);
}
