// tst: grid_rows, a grid's cells fill the size calculate_grid_size gives it: the last one ends a margin from its corner
//  - bare cells of 16 with a gap of 2 and a margin of 4, grid_system run by hand, with 1, 2 and 5 rows
//  - scrolled a row, the second row is where the first was
//  - run: bash bsh/tst.sh grid_rows
#define zox_tst_grid_rows_cell 16
#define zox_tst_grid_rows_columns 3

static byte zox_tst_grid_rows_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_grid_rows_check(ecs* world) {
    const int counts[3] = { 1, 2, 5 };
    const byte2 padding = byte2_single(2), margins = byte2_single(4);
    for (int i = 0; i < 3; i++) {
        const byte2 cells = { zox_tst_grid_rows_columns, counts[i] };
        const int2 size = calculate_grid_size(cells, zox_tst_grid_rows_cell, padding, margins);
        const entity grid = zox_new();
        zox_setv(grid, LayoutSize, size);
        zox_setv(grid, GridSize, cells);
        zox_setv(grid, GridPadding, padding);
        zox_setv(grid, GridMargins, margins);
        zox_setv(grid, ListStart, 0);
        zox_add(grid, Update);
        entity first = 0, under = 0, last = 0;
        for (int j = 0; j < cells.x * cells.y; j++) {
            last = zox_new();
            zox_setv(last, LayoutSize, int2_single(zox_tst_grid_rows_cell));
            zox_setv(last, LayoutPosition, int2_zero);
            zox_setv(last, ChildIndex, j);
            zox_set_parent(world, last, grid);
            first = j ? first : last;
            under = j == cells.x ? last : under;
        }
        zox_run(world, zox_id(grid_system));
        const int2 at = zox_getv(last, LayoutPosition);
        const int half = zox_tst_grid_rows_cell / 2;
        zox_tst_check(at.x + half + margins.x == size.x / 2 && at.y - half - margins.y == -size.y / 2,
            "[%i] rows in [%ix%i]: the last cell is at [%ix%i]", cells.y, size.x, size.y, at.x, at.y);
        if (under) {
            const int2 top = zox_getv(first, LayoutPosition);
            zox_setv(grid, ListStart, 1);
            zox_add(grid, Update);
            zox_run(world, zox_id(grid_system));
            const int2 scrolled = zox_getv(under, LayoutPosition);
            zox_tst_check(int2_equals(scrolled, top), "scrolled a row, the second is at [%ix%i], not the first's [%ix%i]",
                scrolled.x, scrolled.y, top.x, top.y);
        }
        zox_delete(grid);
    }
}

void zox_tsts_ui_grid_rows() {
    zox_tst_add("grid_rows", zox_tst_grid_rows_ready, zox_tst_grid_rows_check, 10);
    zox_tst_set_setup("grid_rows", NULL, 1);
}
