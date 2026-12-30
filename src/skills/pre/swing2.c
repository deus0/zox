static entity spawn_prefab_swing2(ecs* world) {
    zox_prefab();
    zox_prefab_name("swing2");
    zox_setv(e, Position2, float2_zero);
    zox_setv(e, Rotation2, 0);
    zox_setv(e, Scale1, 1);
    zox_setv(e, FlipX, 0);
    zox_setv(e, Brightness, 1);
    zox_setv(e, PictureDepth, 0.15f);      // over who swings it
    zox_setv(e, DestroyInTime, 0.25);
    return e;
}
