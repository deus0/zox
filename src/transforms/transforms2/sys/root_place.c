// a scale out of the two it may have, Scale2 first
static inline float2 scales_to_float2(const Scale1* scale1, const Scale2* scale2) {
    return scale2 ? scale2->value : scale1 ? float2_single(scale1->value) : float2_one;
}

// places what's in 2D, parents first, as root_place3_system does in 3D (what has a 3D place is its)
//  - Position2 is set as one that changed: a mask follows its element by it (masks' mask_layout_changed)
void root_place2_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(LocalPosition2);
    zox_sys_in(LocalRotation2);
    zox_sys_in(LocalScale1);
    zox_sys_in(LocalScale2);
    zox_sys_in_up(Position2);
    zox_sys_in_up(Rotation2);
    zox_sys_in_up(Scale1);
    zox_sys_in_up(Scale2);
    zox_sys_out(Position2);
    zox_sys_out(Rotation2);
    zox_sys_out(Scale1);
    zox_sys_out(Scale2);
    if (zox_has(up_Position2_e, DisableTransform)) {
        return;
    }
    // the nearest scale up, its own first
    const byte is_scale1 = up_Scale1 && up_Scale2 && zox_is_nearer_up(world, up_Position2_e, up_Scale1_e, up_Scale2_e);
    const float2 parent_scale = scales_to_float2(up_Scale1, is_scale1 ? NULL : up_Scale2);
    const float parent_rotation = up_Rotation2 ? up_Rotation2->value : 0;
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(Position2, position);
        const float2 local = LocalPosition2_ ? LocalPosition2_[i].value : float2_zero;
        const float2 local_scale = LocalScale2_ ? LocalScale2_[i].value : LocalScale1_ ? float2_single(LocalScale1_[i].value) : float2_one;
        const float2 place = float2_add(up_Position2->value, float2_rotate(float2_multiply(local, parent_scale), parent_rotation));
        const float2 scale = float2_multiply(parent_scale, local_scale);
        if (Rotation2_) {
            Rotation2_[i].value = parent_rotation + (LocalRotation2_ ? LocalRotation2_[i].value : 0);
        }
        if (Scale2_) {
            Scale2_[i].value = scale;
        } else if (Scale1_) {
            Scale1_[i].value = scale.y;
        }
        if (!float2_equals(place, position->value)) {
            zox_sys_e();
            position->value = place;
            zox_modified(e, Position2);
        }
    }
    zox_sys_on_end();
} zoxd_system(root_place2_system);

// a line's ends, from its parent's place
void root_lines2_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(LocalLinePoints2);
    zox_sys_in_up(Position2);
    zox_sys_in_up(Rotation2);
    zox_sys_in_up(Scale1);
    zox_sys_in_up(Scale2);
    zox_sys_out(LinePoints2);
    const byte is_scale1 = up_Scale1 && up_Scale2 && zox_is_nearer_up(world, up_Position2_e, up_Scale1_e, up_Scale2_e);
    const float2 scale = scales_to_float2(up_Scale1, is_scale1 ? NULL : up_Scale2);
    const float rotation = up_Rotation2 ? up_Rotation2->value : 0;
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(LocalLinePoints2, local);
        zox_sys_o(LinePoints2, line);
        line->start = float2_add(up_Position2->value, float2_rotate(float2_multiply(local->start, scale), rotation));
        line->end = float2_add(up_Position2->value, float2_rotate(float2_multiply(local->end, scale), rotation));
    }
    zox_sys_on_end();
} zoxd_system(root_lines2_system);
