// an npc on its way goes round what's in it: walls the search didn't see, and others, standing or by where they're going
//  - straight on while there's nothing within way_look, else the way nearest to that and to how it's going already that's freest
#define way_look 1.5f           // metres it looks ahead, of its own walking
#define way_apart 0.12f         // metres it keeps from others
#define way_turns 13            // the ways it looks at: ahead, then further to either side each time, up to 135 degrees
#define way_turn 0.3927f        // 22.5 degrees
// what a way costs: turned half round from the straight one, or from how it goes, and shut at once
#define way_cost_turn 1.0f
#define way_cost_change 0.6f
#define way_cost_shut 2.0f
#define way_cost_wait 0.3f      // for someone in its way, not a wall
#define way_patience 1.0f       // seconds it waits, then it goes on and they push each other
#define way_patience_more 3.0f  // and up to this, each its own, so of two that wait for each other one goes first
#define way_slows 0.4f          // metres free: it slows down with less
#define way_ground_wide 0.85f   // of its width: it brushes by a wall

// how far it can go one way before a wall, as wide as it is: by what's at its chest, a step it hops
static float way_free_ground(ecs* world, entity terrain, entity realm, float scale, float3 at, float3 way, float wide, float length) {
    const float3 side = { way.z * wide, 0, -way.x * wide };
    int3 last[2] = { int3_single(INT_MIN), int3_single(INT_MIN) };
    at.y += scale * 0.5f;
    for (float along = scale * 0.5f; along < length; along += scale * 0.5f) {
        const float3 middle = float3_add(at, float3_scale(way, along));
        for (byte i = 0; i < 2; i++) {
            const int3 block = real_position_to_block_position(i ? float3_add(middle, side) : float3_sub(middle, side), scale);
            if (!int3_equals(block, last[i]) && block_is_solid_at(world, terrain, realm, block)) {
                return float_max(0, along - wide);
            }
            last[i] = block;
        }
    }
    return length;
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

// [count] ways, how free each is of others there are (all a query has)
static void way_free_others(ecs* world, query* query, entity e, float3 at, float wide, float speed, float length, const float3* ways,
    int count, float* frees)
{
    zox_sys_query_begin();
    while (zox_sys_query_loop()) {
        zox_sys_begin_2();
        zox_sys_in_2(Position3D);
        zox_sys_in_2(Bounds3D);
        zox_sys_in_2(Velocity3D);
        for (int j = 0; j < it2.count; j++) {
            const float3 off = float3_sub(Position3Ds_2[j].value, at);
            const float3 goes = Velocity3Ds_2[j].value;
            const float reach = length + float3_length(goes) * length / speed + 1;
            if (it2.entities[j] == e || off.x * off.x + off.z * off.z > reach * reach || fabsf(off.y) > 1) {
                continue;
            }
            const float apart = wide + (Bounds3Ds_2[j].value.x + Bounds3Ds_2[j].value.z) / 2 + way_apart;
            for (int i = 0; i < count; i++) {
                frees[i] = float_min(frees[i], way_free_other(off, float3_sub(float3_scale(ways[i], speed), goes), speed, apart, length));
            }
        }
    }
}

// the way it goes, zero where there's no room any way
void way_round_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Bounds3D);
    zox_sys_in(Velocity3D);
    zox_sys_in(TargetPosition);
    zox_sys_in(PathWaypoints);
    zox_sys_out(WayRound);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Bounds3D, half);
        zox_sys_i(Velocity3D, velocity);
        zox_sys_i(TargetPosition, target);
        zox_sys_i(PathWaypoints, points);
        zox_sys_o(WayRound, round);
        const entity terrain = zox_get_link(world, e, TerrainLink);
        const float3 to = { target->value.x - position->value.x, 0, target->value.z - position->value.z };
        if (!zox_valid(terrain) || !points->length || float3_length(to) < 0.01f) {
            continue;
        }
        const entity realm = zox_get_link(world, terrain, RealmLink);
        const float scale = navi_reader(world, terrain).scale, wide = (half->value.x + half->value.z) / 2;
        const float speed = character3_top_speed(world, e).y;
        const float3 left = { points->value[0].x - position->value.x, 0, points->value[0].z - position->value.z };
        const float length = clampf(float3_length(left), 0.3f, way_look);
        const float3 straight = float3_normalize(to);
        const float3 goes = { velocity->value.x, 0, velocity->value.z };
        const float3 going = float3_length(goes) > 0.2f ? float3_normalize(goes) : straight;
        float3 ways[way_turns + 1];     // the last is to wait
        float frees[way_turns + 1];
        for (int k = 0; k < way_turns; k++) {
            ways[k] = way_turned(straight, (k + 1) / 2 * (k & 1 ? way_turn : -way_turn));
            frees[k] = length;
        }
        ways[way_turns] = float3_zero;
        frees[way_turns] = length;
        way_free_others(world, query, e, position->value, wide, speed, length, ways, way_turns + 1, frees);
        int best = 0;
        float least = FLT_MAX;
        const float straight_free = way_free_ground(world, terrain, realm, scale, position->value, straight, wide * way_ground_wide, length);
        const byte by_other = frees[0] < straight_free;
        round->waited = by_other ? round->waited : 0;
        if (by_other && round->waited < way_patience + way_patience_more * (e % 4) / 3) {
            least = way_cost_wait + (1 - frees[way_turns] / length) * way_cost_shut;
            best = way_turns;
        } else if (by_other) {
            frees[0] = straight_free;
        }
        for (int k = 0; k < way_turns; k++) {
            const float turned = (k + 1) / 2 * way_turn / (float) M_PI;
            const float other = acosf(clampf(float3_dot(ways[k], going), -1, 1)) / (float) M_PI;
            const float cost = turned * way_cost_turn + other * way_cost_change;
            if (cost >= least) {
                continue;
            }
            frees[k] = float_min(frees[k], way_free_ground(world, terrain, realm, scale, position->value, ways[k], wide * way_ground_wide, frees[k]));
            const float all = cost + (1 - frees[k] / length) * way_cost_shut;
            if (all < least) {
                least = all;
                best = k;
            }
            if (!k && frees[0] >= length) {
                break;
            }
        }
        round->way = float3_scale(ways[best], float_min(1, frees[best] / way_slows));
        round->waited += best == way_turns ? (float) zox_delta_time : 0;
    }
    zox_sys_on_end();
} zoxd_system(way_round_system);
