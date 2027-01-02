
void bound_position2(int2* position, int4 b) {
    if (position->x < b.x) {
        position->x = b.x;
    }
    if (position->x > b.y) {
        position->x = b.y;
    }
    if (position->y < b.z) {
        position->y = b.z;
    }
    if (position->y > b.w) {
        position->y = b.w;
    }
}

// pixels of a window kept on its parent (its canvas) at the sides and bottom

// a window's centre range on its parent, as a desktop's windows: it can go past the edges, but its top edge stays on
//  (its header can be grabbed) and bound_parent_keep of it at the sides and bottom
int4 bound_to_parent(int2 parent, int2 size, float2 anchor) {
    const int2 keep = { int_min(bound_parent_keep, size.x), int_min(bound_parent_keep, size.y) };
    return (int4) {
        -parent.x * anchor.x - size.x / 2 + keep.x,
        parent.x * (1 - anchor.x) + size.x / 2 - keep.x,
        -parent.y * anchor.y - size.y / 2 + keep.y,
        parent.y * (1 - anchor.y) - size.y / 2 };
}

void limit_element(ecs *world, entity e) {
    if (!zox_valid(e) || !zox_has(e, LayoutPosition) || !zox_has(e, LayoutConstraints)) {
        return;
    }
    LayoutPosition* pixel_position = zox_getm(e, LayoutPosition);
    int4 drag_bounds = zox_getv(e, LayoutConstraints);
    bound_position2(&pixel_position->value, drag_bounds);
}
