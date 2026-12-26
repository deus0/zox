// a grid round what a viewer pictures, a cell a block or whatever's counted: its floor and the walls behind it, by its box's
//  corners in the world and from it to the camera (straight on, only the wall behind; from a corner two)
//  - its lines are the entity's returned, deleted with it, drawn on camera alone
//  - its size in cells, for a label (spawn_view_label): view_grid_size
//  - --grid asks for one of the tools it's an option of (view_grid_on)
static const color view_grid_color = { 190, 198, 212, 255 };
#define view_grid_pixels 2.5f       // a line's width

static inline byte view_grid_on(ecs* world) {
    return zox_has(zox_lookup(world, "debug"), ViewGrid);
}

// a box grown out to whole cells, from a corner of one of them
void view_grid_fit(float3* lower, float3* upper, float3 corner, float cell) {
    const float little = 0.01f;     // of a cell: a box on a line stays there
    const float3 a = float3_scale(float3_sub(*lower, corner), 1 / cell), b = float3_scale(float3_sub(*upper, corner), 1 / cell);
    *lower = float3_add(corner, float3_scale((float3) { floorf(a.x + little), floorf(a.y + little), floorf(a.z + little) }, cell));
    *upper = float3_add(corner, float3_scale((float3) { ceilf(b.x - little), ceilf(b.y - little), ceilf(b.z - little) }, cell));
}

static inline int3 view_grid_cells(float3 lower, float3 upper, float cell) {
    return (int3) { (int) roundf((upper.x - lower.x) / cell), (int) roundf((upper.y - lower.y) / cell), (int) roundf((upper.z - lower.z) / cell) };
}

void view_grid_size(float3 lower, float3 upper, float cell, char* text, int size) {
    const int3 cells = view_grid_cells(lower, upper, cell);
    snprintf(text, size, "%i x %i x %i", cells.x, cells.y, cells.z);
}

static void view_grid_line(ecs* world, entity grid, entity camera, float thick, float3 a, float3 b) {
    const entity e = spawn_line3_alpha(world, a, b, thick, 0, view_grid_color);
    zox_link(world, e, CameraRenderer, camera);
    zox_set_parent(world, e, grid);
}

entity spawn_view_grid(ecs* world, entity camera, float3 lower, float3 upper, float cell, float3 to_camera) {
    const entity e = zox_new();
    zox_set_unique_name(e, "view_grid");
    const int3 cells = view_grid_cells(lower, upper, cell);
    const float back = to_camera.z < 0 ? upper.z : lower.z, side = to_camera.x < 0 ? upper.x : lower.x;
    const byte corner = fabsf(to_camera.x) > 0.01f;       // else its side wall is edge on
    const float thick = view_grid_pixels * float3_length(to_camera);     // a line is that over its distance wide
    for (int i = 0; i <= cells.x; i++) {
        const float x = lower.x + i * cell;
        view_grid_line(world, e, camera, thick, (float3) { x, lower.y, lower.z }, (float3) { x, lower.y, upper.z });
        view_grid_line(world, e, camera, thick, (float3) { x, lower.y, back }, (float3) { x, upper.y, back });
    }
    for (int i = 0; i <= cells.z; i++) {
        const float z = lower.z + i * cell;
        view_grid_line(world, e, camera, thick, (float3) { lower.x, lower.y, z }, (float3) { upper.x, lower.y, z });
        if (corner) {
            view_grid_line(world, e, camera, thick, (float3) { side, lower.y, z }, (float3) { side, upper.y, z });
        }
    }
    for (int i = 0; i <= cells.y; i++) {
        const float y = lower.y + i * cell;
        view_grid_line(world, e, camera, thick, (float3) { lower.x, y, back }, (float3) { upper.x, y, back });
        if (corner) {
            view_grid_line(world, e, camera, thick, (float3) { side, y, lower.z }, (float3) { side, y, upper.z });
        }
    }
    return e;
}
