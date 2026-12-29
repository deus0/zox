// places what's in 3D, parents first: the query goes by depth and gives a parent's place as terms, so nothing
//  walks a tree. One thread, as each depth needs the one before
//  - a root is where it says, and what's under one that isn't placed here (DisableTransform, a terrain's chunk) is one
//  - a parent with no scale passes its own parent's on
//  - a billboard keeps its turn (motion's billboard_system)
//  - no optional term searches up for what's rarely there: it goes to every root to find none (4 times the placing's time)
void root_place3_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(LocalPosition3D);
    zox_sys_in(LocalRotation3D);
    zox_sys_in(LocalScale1);
    zox_sys_in(LocalScale3);
    zox_sys_in_up(Position3D);
    zox_sys_in_up(Rotation3D);
    zox_sys_in_up(Scale1);
    zox_sys_in_up(Scale3);
    zox_sys_out(Position3D);
    zox_sys_out(Rotation3D);
    zox_sys_out(Scale1);
    zox_sys_out(Scale3);
    zox_sys_is(IgnoreParentRotation);
    zox_sys_is(DisableParentScale);
    zox_sys_is(ElementBillboard);
    if (zox_has(up_Position3D_e, DisableTransform)) {
        return;
    }
    // the nearest scale up, its own first
    const byte is_scale1 = up_Scale1 && up_Scale3 && zox_is_nearer_up(world, up_Position3D_e, up_Scale1_e, up_Scale3_e);
    const place3 parent = { up_Position3D->value, up_Rotation3D->value, scales_to_float3(up_Scale1, is_scale1 ? NULL : up_Scale3) };
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(Position3D, position);
        zox_sys_o(Rotation3D, rotation);
        const float3 local_scale = LocalScale3_ ? LocalScale3_[i].value : LocalScale1_ ? float3_single(LocalScale1_[i].value) : float3_one;
        const place3 place = place3_under(parent, (place3) { LocalPosition3D_ ? LocalPosition3D_[i].value : float3_zero,
            LocalRotation3D_ ? LocalRotation3D_[i].value : quaternion_identity, local_scale }, !is_IgnoreParentRotation, !is_DisableParentScale);
        position->value = place.position;
        if (!is_ElementBillboard) {
            rotation->value = place.rotation;
        }
        if (Scale3_) {
            Scale3_[i].value = place.scale;
        } else if (Scale1_) {
            Scale1_[i].value = place.scale.y;
        }
    }
    zox_sys_on_end();
} zoxd_system(root_place3_system);
