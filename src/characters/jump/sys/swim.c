// swimming, while InWater (src/terrains/voxel/collisions/eve/water_splash.c, its lower body in water)
//  - water holds it up against most of its gravity (it sinks slowly) and drags its velocity (it slows, falls in softly)
//  - a jump asked for in water is a stroke up (swim_stroke, eve/jump.c)
//  - walking is slower (character3_top_speed: swim_speed)
//  - at the surface beside a shore, jump jumps out (swim_at_shore)
#define swim_buoyancy 0.85f     // of its gravity held up
#define swim_drag 3.0f          // velocity lost a second, per meter a second
#define swim_power 12.0f        // a stroke up, meters a second a second: about 3.5 up at most
#define swim_speed 0.5f         // of the walk's top speed

// a 2D one's (a jumper's), in its gravity's measure
#define swim2_power 0.42f       // a stroke up, of its gravity
#define swim2_leaps 1.5f        // tiles a second down, sinking faster it doesn't leap out: it goes under first

// at the water's surface (air over its block), a solid block beside the air: a shore to climb onto
static inline byte swim_at_shore(ecs* world, entity e) {
    const entity terrain = zox_get_link(world, e, TerrainLink);
    if (!zox_valid(terrain) || !zox_has(e, InsideBlockPosition)) {
        return 0;
    }
    const int3 up = physics3_up_block(zox_has(e, Gravity3D) ? zox_getv(e, Gravity3D) : float3_zero);
    const int3 above = int3_add(zox_getv(e, InsideBlockPosition), up);
    entity over;
    if (!terrain_voxel_known(world, terrain, above, &over) || over) {
        return 0;
    }
    entity_table blocks = { 0 };
    entity_table_of(&blocks, world, block_level_of);
    // the 4 sides round up
    const int3 sides[6] = { int3_left, int3_right, int3_down, int3_up, int3_forward, int3_backward };
    for (byte i = 0; i < 6; i++) {
        if (int3_dot(sides[i], up) != 0) {
            continue;
        }
        const entity voxel = terrain_voxel_at(world, terrain, int3_add(above, sides[i]));
        if (voxel && !entity_table_get(&blocks, voxel)) {
            return 1;
        }
    }
    return 0;
}

// a stroke up, its up: a frame of it
static inline void swim_stroke(ecs* world, entity e) {
    const float3 up = physics3_up(zox_has(e, Gravity3D) ? zox_getv(e, Gravity3D) : float3_zero);
    float3_add_float3_p(&zox_getm(e, Acceleration3D)->value, float3_scale(up, swim_power));
}

// a 2D body in water with none over its middle's tile, not still falling in: it can leap out
static inline byte swim2_at_surface(ecs* world, entity e) {
    const entity terrain = zox_get_link(world, e, TerrainLink);
    if (!zox_valid(terrain) || !zox_has(terrain, Scale1) || !zox_has(e, InsideBlockPosition)) {
        return 0;
    }
    const int3 in = zox_getv(e, InsideBlockPosition);
    return zox_getv(e, Velocity2D).y > -swim2_leaps * zox_getv(terrain, Scale1) &&
        !chunk2_read_world_tile(world, terrain, (int2) { in.x, in.y + 1 });
}

static inline void swim2_stroke(ecs* world, entity e) {
    zox_getm(e, Acceleration2D)->value.y -= zox_getv(e, Gravity2D).y * swim2_power;
}

// a 2D jumper in water, as in 3D: held up, dragged. Sideways its walk's push is what slows it
void swim2_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_in(Velocity2D);
    zox_sys_in(Gravity2D);
    zox_sys_out(Acceleration2D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(Velocity2D, velocity);
        zox_sys_i(Gravity2D, gravity);
        zox_sys_o(Acceleration2D, acceleration);
        acceleration->value.y -= gravity->value.y * swim_buoyancy + velocity->value.y * swim_drag;
    }
    zox_sys_on_end();
} zoxd_system(swim2_system);

void swim_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_in(Velocity3D);
    zox_sys_in(Gravity3D);
    zox_sys_out(Acceleration3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(Velocity3D, velocity);
        zox_sys_i(Gravity3D, gravity);
        zox_sys_o(Acceleration3D, acceleration);
        float3 force = float3_scale(gravity->value, -swim_buoyancy);
        float3_add_float3_p(&force, float3_scale(velocity->value, -swim_drag));
        float3_add_float3_p(&acceleration->value, force);
    }
    zox_sys_on_end();
} zoxd_system(swim_system);
