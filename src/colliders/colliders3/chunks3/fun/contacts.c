// a turned box against a world of cells: its contacts, cell by cell in x, then y, then z
//  - the first of two as deep wins, so the order of the cells is part of the answer

// a cell's own box
static inline obb collider_cell_box(int3 cell, float scale) {
    const float half = scale * 0.5f;
    return obb_aligned(float3_add((float3) { cell.x * scale, cell.y * scale, cell.z * scale }, float3_single(half)), float3_single(half));
}

// the cells round a box (its axis aligned reach), `shrink` in from it on each side
static inline void collider_grid3_range(const collider_grid3* grid, const obb* box, float shrink, int3* from, int3* to) {
    const float3 reach = float3_sub(obb_bounds(box), float3_single(shrink));
    *from = collider_grid3_cell(grid, float3_sub(box->centre, reach));
    *to = collider_grid3_cell(grid, float3_add(box->centre, reach));
}

// is a box, moved to `centre`, in a cell of a kind (collider_cell_*)? A face it only touches doesn't count
static inline byte collider_grid3_overlaps(collider_grid3* grid, obb box, float3 centre, byte kind) {
    const float skin = grid->scale * 0.001f;
    box.centre = centre;
    int3 from, to, cell;
    obb_axes axes;
    axes.count = 0;
    collider_grid3_range(grid, &box, skin, &from, &to);
    for (cell.x = from.x; cell.x <= to.x; cell.x++) {
        for (cell.y = from.y; cell.y <= to.y; cell.y++) {
            for (cell.z = from.z; cell.z <= to.z; cell.z++) {
                if (!(collider_grid3_flags(grid, cell) & kind)) {
                    continue;
                }
                const obb other = collider_cell_box(cell, grid->scale);
                float3 normal;
                float depth;
                if (!axes.count) {
                    axes = obb_axes_new(&box, &other);
                }
                if (obb_axes_contact(&axes, float3_sub(box.centre, other.centre), &normal, &depth) && depth > skin) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

// a box's deepest contact with a solid cell (separating axes, obb_contact), its way out and depth
//  - a buried face (the next cell over along the way out's main axis is solid: an inner seam or an edge's graze)
//    belongs to that neighbour, the cell is skipped, never pushed out another way (that axis' overlap is usually a
//    whole cell, which launches the box on top of it)
//  - `along`: only contacts whose way out is along it (the floor's), any without
static inline byte collider_grid3_deepest(collider_grid3* grid, const obb* box, const float3* along, float3* normal, float* depth) {
    byte found = 0;
    *depth = 0;
    int3 from, to, cell;
    obb_axes axes;
    axes.count = 0;
    collider_grid3_range(grid, box, 0, &from, &to);
    for (cell.x = from.x; cell.x <= to.x; cell.x++) {
        for (cell.y = from.y; cell.y <= to.y; cell.y++) {
            for (cell.z = from.z; cell.z <= to.z; cell.z++) {
                if (!collider_grid3_solid(grid, cell)) {
                    continue;
                }
                const obb other = collider_cell_box(cell, grid->scale);
                float3 n;
                float d;
                if (!axes.count) {
                    axes = obb_axes_new(box, &other);
                }
                if (!obb_axes_contact(&axes, float3_sub(box->centre, other.centre), &n, &d) || d <= *depth) {
                    continue;   // touching, not in it, or shallower
                }
                if (along && float3_dot(n, *along) <= 0.7f) {
                    continue;
                }
                const byte axis = float3_main_axis(n);
                int3 neighbor = cell;
                *int3_axis(&neighbor, axis) += float3_axis_value(n, axis) > 0 ? 1 : -1;
                if (collider_grid3_solid(grid, neighbor)) {
                    continue;
                }
                found = 1;
                *normal = n;
                *depth = d;
            }
        }
    }
    return found;
}

// a cell's face and those level with it beside it, as one box: what lies over a seam rests on both sides of it
static inline obb collider_grid3_face(collider_grid3* grid, int3 cell, float3 normal) {
    obb box = collider_cell_box(cell, grid->scale);
    const byte out = float3_main_axis(normal);
    const int sign = float3_axis_value(normal, out) > 0 ? 1 : -1;
    for (byte axis = 0; axis < 3; axis++) {
        for (int side = -1; side <= 1 && axis != out; side += 2) {
            int3 beside = cell;
            *int3_axis(&beside, axis) += side;
            int3 over = beside;
            *int3_axis(&over, out) += sign;
            if (collider_grid3_solid(grid, beside) && !collider_grid3_solid(grid, over)) {
                *float3_axis(&box.half, axis) += grid->scale * 0.5f;
                *float3_axis(&box.centre, axis) += grid->scale * 0.5f * side;
            }
        }
    }
    return box;
}

// the deepest a thin box (a limb) is in a cell, out by the nearest of its open faces: one lying over the seam of two cells is
//  shallower across it than up, that way's buried
static inline byte collider_grid3_face_out(collider_grid3* grid, const obb* box, float3* normal, float* depth, int3* in) {
    byte found = 0;
    *depth = 0;
    int3 from, to, cell;
    obb_axes axes;
    axes.count = 0;
    const float3 reach = obb_bounds(box);
    collider_grid3_range(grid, box, 0, &from, &to);
    for (cell.x = from.x; cell.x <= to.x; cell.x++) for (cell.y = from.y; cell.y <= to.y; cell.y++) for (cell.z = from.z; cell.z <= to.z; cell.z++) {
        if (!collider_grid3_solid(grid, cell)) {
            continue;
        }
        const obb other = collider_cell_box(cell, grid->scale);
        float3 n;
        float d;
        if (!axes.count) {
            axes = obb_axes_new(box, &other);
        }
        if (!obb_axes_contact(&axes, float3_sub(box->centre, other.centre), &n, &d)) {
            continue;
        }
        float least = 1e9f;
        for (byte side = 0; side < 6; side++) {
            const byte axis = side >> 1;
            const int sign = side & 1 ? 1 : -1;
            int3 over = cell;
            *int3_axis(&over, axis) += sign;
            const float off = (float3_axis_value(box->centre, axis) - float3_axis_value(other.centre, axis)) * sign;
            const float deep = grid->scale * 0.5f + float3_axis_value(reach, axis) - off;
            if (deep < least && !collider_grid3_solid(grid, over)) {
                least = deep;
                n = float3_zero;
                *float3_axis(&n, axis) = sign;
            }
        }
        if (least < 1e9f && least > *depth) {
            found = 1;
            *normal = n;
            *depth = least;
            *in = cell;
        }
    }
    return found;
}
