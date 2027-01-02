#define stray_seconds 20.0      // how long a critter strays, and how long till it may again
#define stray_chance 3          // one in this many of them

// if one strays at a time, off to colder ground: from who it is and when alone, nothing kept
static inline byte npc_strays(uint seed, double time) {
    return position_seed(seed, (int3) { (uint) (time / stray_seconds + seed % 64 / 64.0), 1, 0 }) % stray_chance == 0;
}

// metres from its place (HomePosition) before it turns back
#define wander_leash 12.0f

static inline byte wander_is_far(float3 at, float3 home) {
    const float x = home.x - at.x, z = home.z - at.z;
    return x * x + z * z > wander_leash * wander_leash;
}

// what an npc likes to wander over: a critter goes where it's as warm as here or warmer, now and then to any open ground (npc_strays),
//  a lower monster keeps to the mild and the cold, neither where nobody can stand. Others anywhere
//  - homeward: heading home, wherever it can walk
static byte wander_taste(ecs* world, entity e, byte here, byte homeward, NaviTaste* taste) {
    if (!zox_has(e, Critter) && !zox_has(e, Monster)) {
        return 0;
    }
    const byte critter = zox_has(e, Critter), stood = here == navi_unknown ? navi_none : here;
    const byte warmth = npc_strays((uint) e, zox_current_time) ? byte_min(stood, navi_mild) : stood;
    *taste = (NaviTaste) { navi_none + 1, critter || homeward ? navi_unknown : byte_max(navi_mild, stood), critter && !homeward ? warmth : 0 };
    return 1;
}

// from it to where it wanders, a length off or as far as the ground is to its taste, zero if there's nowhere for it to go
static float3 wander_spot(ecs* world, entity e, float3 position, float3 way, float length, byte homeward) {
    const entity terrain = zox_get_link(world, e, TerrainLink);
    if (!zox_valid(terrain) || !zox_has(terrain, ChunkLinks) || !zox_has(terrain, BlockScale) || !zox_has(e, Bounds3D)) {
        return float3_scale(way, length);
    }
    const float scale = zox_getv(terrain, BlockScale);
    const int3 at = navi_feet(position, zox_getv(e, Bounds3D), scale);
    NaviTaste taste;
    if (!wander_taste(world, e, navi_heat_at(world, terrain, at), homeward, &taste)) {
        return float3_scale(way, length);
    }
    return navi_way(world, terrain, position, way, length, at.y, taste);
}

// an npc wandering: its heading (to its TargetPosition, set wander_length ahead each frame) turned as it looks around,
//  its target set ahead along it again; past its leash it heads home
//  - over ground it likes (wander_taste): straight on while there's room, else its longest way; with none it stands and looks for one
//  - by its clock (ClockDelta, its realm's): paused it doesn't turn
void wander_system(iter* it) {
    zox_sys_on_begin();
    const float wander_length    = 5.0f;  // units per second
    zox_sys_world()
    zox_sys_begin()
    zox_sys_in(Behaviour)
    zox_sys_in(Position3D)
    zox_sys_out(TargetPosition)
    zox_sys_in(ClockDelta)
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Behaviour, behaviour)
        zox_sys_i(Position3D, position)
        zox_sys_o(TargetPosition, target)
        zox_sys_i(ClockDelta, clock)
        // only wander if in “wander” mode and not frozen (its clock stopped: paused)
        if (behaviour->value != zox_behaviour_wander || clock->value <= 0) {
            continue;
        }
        // its heading: to its target, set ahead last frame (none, or one from another behaviour far off: any way), turned
        //  the way it looks as it looks around (npc_look_around): it bends its way for a while, else goes straight on
        float3 heading = float3_sub(target->value, position->value);
        heading.y = 0;
        const float ahead = float3_length(heading);
        if (ahead < 0.01f || ahead > wander_length * 2) {
            heading = (float3) { (zox_rand() % 100) * 0.01f - 0.5f, 0, (zox_rand() % 100) * 0.01f - 0.5f };
        }
        const float turn = npc_look_around((uint) e, zox_current_time).x * clock->value;
        heading = float3_normalize(float4_rotate_float3(quaternion_from_euler((float3) { 0, turn, 0 }), heading));
        // leashed: past it, it heads home (until the search for a way there, doc/plans/pathfinding.md)
        byte homeward = 0;
        if (zox_has(e, HomePosition)) {
            const float3 home = zox_getv(e, HomePosition);
            if (wander_is_far(position->value, home)) {
                heading = float3_normalize((float3) { home.x - position->value.x, 0, home.z - position->value.z });
                homeward = 1;
            }
        }

        const float3 spot = wander_spot(world, e, position->value, heading, wander_length, homeward);

        // Move slightly in that direction
        target->value = float3_add(position->value, spot);

        if (is_debug_wander) {
            const float debug_length = 1.0f;
            float3 start = position->value;
            debug_linec(world, start, float3_add(start, float3_scale(heading, debug_length)), color_rgb_yellow);
            debug_linec(world, start, target->value, color_rgb_cyan);
        }
    }
    zox_sys_on_end();
} zoxd_system(wander_system);

// simple wander, adds acceleration to entity's with wander tag
// similar to player, make move forward, make rotate randomly

// todo: make similar to flee, just set target position randomly
