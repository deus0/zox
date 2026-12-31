#define splash2_speed 3.0f      // units a second down into water, slower it slips in
#define splash2_drops 14
#define splash2_life 0.5f

// a 2D body's in another block (sys/inside.c): InWater while it's a liquid
static void inside_water2_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(InsideBlock);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(InsideBlock, inside);
        const entity terrain = zox_get_link(world, e, TerrainLink);
        const entity block = zox_valid(terrain) ? find_block2(world, zox_get_parent(world, terrain), inside->value) : 0;
        if (block && zox_getv(block, BlockMaterial) == zox_block_material_liquid) {
            zox_add(e, InWater);
        } else {
            zox_remove(e, InWater);
        }
    }
}

// drops thrown up from the surface over a body, fallen back in half a second
static void spawn_splash2(ecs* world, float2 at, float speed, float scale) {
    for (int i = 0; i < splash2_drops; i++) {
        const byte light = randf_range(0, 1) > 0.5f;
        const entity e = zox_ins(world, prefab_particle2_quad);
        zox_setv(e, Position2, ((float2) { at.x + randf_range(-0.6f, 0.6f) * scale, at.y }));
        zox_setv(e, Velocity2D, ((float2) { randf_range(-1.6f, 1.6f), randf_range(0.25f, 0.6f) * speed }));
        zox_setv(e, Gravity2D, ((float2) { 0, -16 }));
        zox_setv(e, Scale1, scale * (light ? 0.09f : 0.14f));
        zox_setv(e, Color, (light ? (color) { 224, 244, 255, 255 } : (color) { 96, 168, 232, 255 }));
        zox_setv(e, DestroyInTime, randf_range(0.5f, 1) * splash2_life);
    }
}

// one came into water: falling in fast it splashes
static void water2_splash_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position2);
    zox_sys_in(Velocity2D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position2, position);
        zox_sys_i(Velocity2D, velocity);
        const entity terrain = zox_get_link(world, e, TerrainLink);
        if (velocity->value.y > -splash2_speed || !zox_valid(terrain)) {
            continue;
        }
        const float scale = zox_getv(terrain, Scale1);
        spawn_splash2(world, (float2) { position->value.x, ceilf(position->value.y / scale) * scale }, -velocity->value.y, scale);
        spawn_sound_effect(world, sound_effect_splash, e);
    }
}
