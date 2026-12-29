// tst: transform3_scale_nearest, what's under a parent with no scale of its own is placed by the nearest scale up, whichever kind it is
//  - a character squashed (its Scale3, a pounce's), a canvas over it of its own Scale1, a bar on it with none, a letter on that: the letter goes by
//    the canvas's. By the character's its letters and bar were as far apart as can be
//  - the other way round too: a Scale3 between them and a Scale1 further up
//  - run: bash bsh/tst.sh transform3_scale_nearest
static entity zox_tst_scale_nearest_child(ecs* world, entity parent, float3 local) {
    const entity e = zox_new();
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, LocalPosition3D, local);
    zox_set_parent_non_fragment(world, e, parent);
    return e;
}

static void zox_tst_transform3_scale_nearest_check(ecs* world) {
    for (byte i = 0; i < 2; i++) {
        const entity character = zox_new();
        zox_setv(character, Position3D, float3_zero);
        zox_setv(character, Rotation3D, quaternion_identity);
        const entity canvas = zox_tst_scale_nearest_child(world, character, float3_zero);
        zox_add(canvas, DisableParentTransform);
        if (i) {
            zox_setv(character, Scale1, 1);
            zox_setv(canvas, Scale3, float3_single(0.25f));
        } else {
            zox_setv(character, Scale3, float3_one);
            zox_setv(canvas, Scale1, 0.25f);
        }
        const entity bar = zox_tst_scale_nearest_child(world, canvas, (float3) { 2, 0, 0 });
        const entity letter = zox_tst_scale_nearest_child(world, bar, (float3) { 4, 0, 0 });
        zox_run(world, zox_id(root_place3_system));
        const float at = zox_getv(bar, Position3D).x, far_at = zox_getv(letter, Position3D).x;
        zox_tst_check(at == 0.5f, "[%i] the bar is at [%f], not [0.5]", i, at);
        zox_tst_check(far_at == 1.5f, "[%i] the letter is at [%f], not [1.5]", i, far_at);
        zox_delete(character);
    }
}
