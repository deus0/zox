int2 get_line_element_mid_point(ecs *world, entity e) {
    if (zox_has(e, LayoutLinePoints)) {
        const LayoutLinePoints *local_points = zox_get(e, LayoutLinePoints);
        int2 xy_line = local_points->start;
        int2 position = local_points->end;
        position = int2_sub(position, xy_line);
        int2_divide_int_p(&position, 2);
        int2_add_p(&position, xy_line);
        return position;
    }
    return int2_zero;
}
