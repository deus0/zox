// an npc on its way (PathWaypoints), or wandering, goes round what's in it: others, standing or by where they're going, and what it can't walk over
//  - straight on while there's nothing within way_look, else the way nearest to that and to how it's going already that's freest
//  - for someone it waits a little, then goes on and they push each other past
//  - each looks way_rate times a second, all of them spread over the frames. Between, it holds its turn off the straight way (npc_move_system)
//  - who's about: by the chunks round it (ChunkEntities). The ground: by its heat, so doors and steps are ways, a wall and a ledge aren't
//  - one that wanders minds only who's in its way: it wanders over ground it likes already (wander_spot)
#define way_rate 8
#define way_ahead 0.1f          // seconds: it looks from where it will be, it can't turn at once
#define way_about 3.0f          // metres: others further off aren't looked at
#define way_look 1.5f           // metres it looks ahead, of its own walking
#define way_apart 0.12f         // metres it keeps from others
#define way_turns 13            // the ways it looks at: ahead, then further to either side each time, up to 135 degrees
#define way_turn 0.3927f        // 22.5 degrees
// what a way costs: turned half round from the straight one, or from how it goes, and shut at once
#define way_cost_turn 1.0f
#define way_cost_change 0.6f
#define way_cost_shut 2.0f
#define way_cost_brush 0.25f    // straight on by a corner it brushes: a little aside is better, but not turning from a doorway
#define way_cost_wait 0.3f      // for someone in its way, not a wall
#define way_patience 1.0f       // seconds it waits, then it goes on and they push each other
#define way_slows 0.4f          // metres free: it slows down with less
#define way_ground_wide 0.85f   // of its width: it brushes by a wall

// how far it can walk one way, as wide as it is
static float way_free_ground(NaviReader* reader, float3 at, int feet, float3 way, float wide, float length) {
    const float3 side = { way.z * wide, 0, -way.x * wide };
    const NaviTaste any = { navi_none + 1, navi_unknown, 0 };
    const float step = reader->scale * 0.5f;    // what a reach is short of what ended it
    const float reach = float_min(navi_way_reach(reader, float3_add(at, side), way, length, reader->scale, feet, any),
        navi_way_reach(reader, float3_sub(at, side), way, length, reader->scale, feet, any));
    return reach + step > length ? length : float_max(0, reach + step - wide);
}

// how far before it's by another, both going on as they do
//  - off: from it to the other, closes: how fast that shrinks, apart: how near they may come
static float way_free_other(float3 off, float3 closes, float speed, float apart, float length) {
    const float towards = off.x * closes.x + off.z * closes.z, fast = closes.x * closes.x + closes.z * closes.z;
    const float gap = off.x * off.x + off.z * off.z - apart * apart;
    if (towards <= 0 || fast < 0.0001f) {
        return length;
    }
    if (gap <= 0) {
        return 0;
    }
    const float root = towards * towards - fast * gap;
    return root < 0 ? length : float_min(length, (towards - sqrtf(root)) / fast * speed);
}

static inline float3 way_turned(float3 way, float angle) {
    const float c = cosf(angle), s = sinf(angle);
    return (float3) { way.x * c + way.z * s, way.y, way.z * c - way.x * s };
}

// how far off the straight one each way it looks at is
static inline float way_angle(int k) {
    return (k + 1) / 2 * (k & 1 ? way_turn : -way_turn);
}

// one's turn to look about, by the time alone
static inline byte way_looks(entity e) {
    const double each = (e % 16) / 16.0;
    return floor(zox_current_time * way_rate + each) != floor((zox_current_time - zox_delta_time) * way_rate + each);
}

// one looking about: where it is, how wide it is and fast it goes
typedef struct {
    entity e;
    float3 at;
    float wide, speed, length;      // length: how far it looks
} WayLook;

// how free each of [count] ways is of one there. Where it is comes first: most in a chunk are too far off
static void way_free_one(ecs* world, const WayLook* look, entity other, const float3* ways, int count, float* frees) {
    if (other == look->e || !zox_valid(other) || !zox_has(other, Position3D)) {
        return;
    }
    const float3 off = float3_sub(zox_getv(other, Position3D), look->at);
    if (off.x * off.x + off.z * off.z > way_about * way_about || fabsf(off.y) > 1 || !zox_has(other, Character) || zox_has(other, Dead) ||
        !zox_has(other, Velocity3D) || !zox_has(other, Bounds3D))
    {
        return;
    }
    const float3 goes = zox_getv(other, Velocity3D), half = zox_getv(other, Bounds3D);
    const float apart = look->wide + (half.x + half.z) / 2 + way_apart;
    for (int i = 0; i < count; i++) {
        frees[i] = float_min(frees[i], way_free_other(off, float3_sub(float3_scale(ways[i], look->speed), goes), look->speed, apart, look->length));
    }
}

// and of all in the chunks round it, each read under its lock: they change on workers
static void way_free_others(ecs* world, entity terrain, const WayLook* look, const float3* ways, int count, float* frees) {
    const float scale = zox_getv(terrain, BlockScale);
    const int length = octree_size(zox_getv(terrain, NodeDepth));
    const float3 about = { way_about, 1, way_about };
    const int3 from = real_position_to_chunk_position(float3_sub(look->at, about), length, scale);
    const int3 to = real_position_to_chunk_position(float3_add(look->at, about), length, scale);
    const ChunkLinks* chunks = zox_get(terrain, ChunkLinks);
    for (int x = from.x; x <= to.x; x++) for (int y = from.y; y <= to.y; y++) for (int z = from.z; z <= to.z; z++) {
        const entity chunk = int3_hashmap_get(chunks->value, (int3) { x, y, z });
        if (!zox_valid(chunk) || !zox_has(chunk, ChunkEntities)) {
            continue;
        }
        ChunkEntities* entities = (ChunkEntities*) zox_get(chunk, ChunkEntities);
        spin_lock_read(&entities->lock);
        for (int i = 0; i < entities->length; i++) {
            way_free_one(world, look, entities->value[i], ways, count, frees);
        }
        spin_unlock_read(&entities->lock);
    }
}

// if it's going somewhere of its own: its way, or about. In a fight, fleeing or following it isn't
static inline byte way_is_going(byte behaviour) {
    return behaviour == zox_behaviour_path || behaviour == zox_behaviour_wander;
}

// metres to its way's next point, level, 0 without one. As far as it looks while it wanders
static inline float way_left(ecs* world, entity e, byte behaviour, float3 at) {
    if (behaviour != zox_behaviour_path) {
        return way_look;
    }
    const PathWaypoints* points = zox_get(e, PathWaypoints);
    return points && points->length ? float3_length((float3) { points->value[0].x - at.x, 0, points->value[0].z - at.z }) : 0;
}

void way_round_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Behaviour);
    zox_sys_in(Position3D);
    zox_sys_in(Bounds3D);
    zox_sys_in(Velocity3D);
    zox_sys_in(TargetPosition);
    zox_sys_out(WayRound);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Behaviour, behaviour);
        zox_sys_i(Position3D, position);
        zox_sys_i(Bounds3D, half);
        zox_sys_i(Velocity3D, velocity);
        zox_sys_i(TargetPosition, target);
        zox_sys_o(WayRound, round);
        const entity terrain = zox_get_link(world, e, TerrainLink);
        const float3 to = { target->value.x - position->value.x, 0, target->value.z - position->value.z };
        const float left = way_left(world, e, behaviour->value, position->value);
        if (!way_looks(e) || !way_is_going(behaviour->value) || !zox_valid(terrain) || float3_length(to) < 0.01f || left <= 0) {
            continue;
        }
        const float3 goes = { velocity->value.x, 0, velocity->value.z };
        const WayLook look = { e, float3_add(position->value, float3_scale(goes, way_ahead)),
            (half->value.x + half->value.z) / 2, character3_top_speed(world, e).y, clampf(left, 0.3f, way_look) };
        const float3 straight = float3_normalize(to);
        const float3 going = float3_length(goes) > 0.2f ? float3_normalize(goes) : straight;
        float3 ways[way_turns + 1];     // the last is to wait
        float frees[way_turns + 1];
        for (int k = 0; k <= way_turns; k++) {
            ways[k] = k == way_turns ? float3_zero : way_turned(straight, way_angle(k));
            frees[k] = look.length;
        }
        way_free_others(world, terrain, &look, ways, way_turns + 1, frees);
        if (behaviour->value == zox_behaviour_wander && frees[0] >= look.length) {
            *round = (WayRound) { 0 };     // nobody in its way
            continue;
        }
        NaviReader reader = navi_reader(world, terrain);
        const int feet = navi_feet(position->value, half->value, reader.scale).y;
        int best = 0;
        float least = FLT_MAX;
        const float straight_free = way_free_ground(&reader, look.at, feet, straight, 0, look.length);     // by its middle
        const byte brushes = way_free_ground(&reader, look.at, feet, straight, look.wide * way_ground_wide, look.length) < straight_free;
        const byte by_other = frees[0] < straight_free;
        round->waited = by_other ? round->waited : 0;
        if (by_other && round->waited < way_patience) {
            least = way_cost_wait + (1 - frees[way_turns] / look.length) * way_cost_shut;
            best = way_turns;
        } else if (by_other) {
            frees[0] = straight_free;
        }
        for (int k = 0; k < way_turns; k++) {
            const float other = acosf(clampf(float3_dot(ways[k], going), -1, 1));
            const float cost = (fabsf(way_angle(k)) * way_cost_turn + other * way_cost_change) / (float) M_PI + (!k && brushes) * way_cost_brush;
            if (cost + (1 - frees[k] / look.length) * way_cost_shut >= least) {     // the ground can only make it dearer
                continue;
            }
            frees[k] = float_min(frees[k], k ? way_free_ground(&reader, look.at, feet, ways[k], look.wide * way_ground_wide, look.length) : straight_free);
            const float all = cost + (1 - frees[k] / look.length) * way_cost_shut;
            if (all < least) {
                least = all;
                best = k;
            }
            if (!k && !brushes && frees[0] >= look.length) {
                break;
            }
        }
        const byte waits = best == way_turns;
        round->turn = waits ? 0 : way_angle(best);
        round->slowed = waits ? 1 : 1 - float_min(1, frees[best] / way_slows);
        round->waited += waits ? 1.0f / way_rate : 0;
    }
    zox_sys_on_end();
} zoxd_system(way_round_system);
