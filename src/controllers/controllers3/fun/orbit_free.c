// where an orbit camera can be: the land under it and what's between it and what it looks at

// the land its target's on, if it's smooth; nowhere else is there any to keep over
typedef struct {
    collider_heights3 heights;
    float3 origin;
    byte known;
} orbit_ground;

static orbit_ground orbit_ground_get(ecs* world, entity target) {
    orbit_ground ground = { .known = 0 };
    const entity terrain = zox_get_link(world, target, TerrainLink);
    if (poly_ground(world, terrain, &ground.heights)) {
        ground.origin = zox_getv(terrain, Position3D);
        ground.known = 1;
    }
    return ground;
}

static inline float orbit_ground_height(const orbit_ground* ground, float3 at) {
    return !ground->known ? -INFINITY : ground->origin.y + collider_height_at(ground->heights.heights, ground->heights.cells, ground->heights.size,
        at.x - ground->origin.x, at.z - ground->origin.z);
}

// how much the land rises over the next few metres of a way (1 is 45 degrees)
static float orbit_ground_rise(const orbit_ground* ground, float3 at, float3 way) {
    const float metres = 3;
    return ground->known ? (orbit_ground_height(ground, float3_add(at, float3_scale(way, metres))) - orbit_ground_height(ground, at)) / metres : 0;
}

// the lowest pitch that sees what it looks at over the land, from so far off
static float orbit_ground_pitch(const orbit_ground* ground, float3 focus, float yaw, float distance, float clear) {
    float rises = -INFINITY;
    for (int i = 2; i <= 12 && ground->known; i++) {
        const float off = distance * i / 12;
        const float3 at = { focus.x + sinf(yaw) * off, 0, focus.z + cosf(yaw) * off };
        rises = fmaxf(rises, (orbit_ground_height(ground, at) + clear * i / 12 - focus.y) / off);
    }
    return atanf(rises);
}

// how far along a line it first gets in an upright column (CameraBlock) by its side, INFINITY if it doesn't or begins in it
static float orbit_column_ray(float3 from, float3 way, float3 foot, float3 column) {
    const float2 off = { from.x - foot.x, from.z - foot.z };
    const float flat = way.x * way.x + way.z * way.z, along = off.x * way.x + off.y * way.z;
    const float half = along * along - flat * (off.x * off.x + off.y * off.y - column.x * column.x);
    if (flat < 1e-6f || half <= 0) {
        return INFINITY;
    }
    const float met = (-along - sqrtf(half)) / flat, up = from.y + way.y * met - foot.y;
    return met > 0 && up > column.y && up < column.z ? met : INFINITY;
}

// how far from what it looks at a camera can be on its way out to a place, before something's between them
//  - land, blocks, solid boxes, boulders and what says it blocks a view (CameraBlock). A post hides nobody
#define orbit_free_margin 0.2f      // metres it keeps from it
#define orbit_free_least 0.25f      // metres, half a loose body: smaller ones hide nobody
static float orbit_free(ecs* world, entity target, const orbit_ground* ground, float3 focus, float3 to) {
    const float3 line = float3_sub(to, focus);
    const float length = float3_length(line);
    if (length <= 0) {
        return INFINITY;
    }
    const float3 way = float3_scale(line, 1 / length);
    float open = INFINITY, along;
    float3 normal;
    if (ground->known && collider_heights_ray(ground->heights, float3_sub(focus, ground->origin), float3_sub(to, ground->origin), &along, &normal)) {
        open = along * length;
    }
    const entity terrain = zox_get_link(world, target, TerrainLink);
    RaycastVoxelData ray = { 0 };
    if (!ground->known && zox_valid(terrain) && zox_has(terrain, ChunkLinks) && raycast_terrain(world, target, terrain, focus, way, length, &ray) &&
        ray.result != rayhit_character) {
        open = fminf(open, ray.distance);
    }
    zox_each_begin(SolidBox);
        obb box;
        if (e != target && zox_has(e, Bounds3D) && fmaxf(zox_getv(e, Bounds3D).x, zox_getv(e, Bounds3D).z) >= orbit_free_least && collider_moving_box(world, e, &box) && obb_ray(&box, focus, to, &along, &normal)) {
            open = fminf(open, along * length);
        }
    zox_each_end();
    zox_each_begin(Loose3D);
        const float3 half = zox_getv(e, Bounds3D);
        if (fminf(half.x, fminf(half.y, half.z)) < orbit_free_least) {
            continue;
        }
        const obb box = obb_new(zox_getv(e, Position3D), zox_getv(e, Rotation3D), half);
        if (obb_ray(&box, focus, to, &along, &normal)) {
            open = fminf(open, along * length);
        }
    zox_each_end();
    zox_each_begin(CameraBlock);
        const float met = orbit_column_ray(focus, way, zox_getv(e, Position3D), zox_getv(e, CameraBlock));
        open = met < length ? fminf(open, met) : open;
    zox_each_end();
    return open - orbit_free_margin;
}
