// who a melee skill's hit meets and the way it goes at them, in its caller's room for body2_most. The hit is melee_hit's, 3D's and 2D's
typedef struct {
    entity hit;
    float3 way;
} melee_found;

#define melee_out_of_range -1

// what a 3D user's ray is on: a character, or a terrain's chunk (its block the ray's)
static int find_melee3(ecs* world, entity skill, entity user, melee_found* found) {
    const RaycastVoxelData* raycast = raycast_of(world, user);
    if (!raycast || !zox_valid(raycast->chunk)) {
        return 0;
    }
    const float range = zox_getv(skill, SkillRange);
    if (!range) {
        zox_loge("User [%s]'s Skill [%s] Range is 0", zox_getn(user), zox_getn(skill));
    }
    if (!debug_ray_big_range && range && raycast->distance > range) {
        return melee_out_of_range;
    }
    found[0] = (melee_found) { raycast->chunk, raycast->normal };
    return 1;
}

// its 2D twin: all in its range and arc (SkillArc) before its user, by their chunks' lists
//  - one it stands on is hit whichever way it faces
static int find_melee2(ecs* world, entity skill, entity user, melee_found* found) {
    const entity terrain = zox_get_link(world, user, TerrainLink);
    if (!zox_valid(terrain)) {
        return 0;
    }
    const float2 at = zox_getv(user, Position2), way = user_way2(world, user);
    const float range = zox_getv(skill, SkillRange), least = cosf(zox_getv(skill, SkillArc) / 2);
    entity bodies[body2_most];
    const int looked = find_bodies2_near(world, terrain, at, range + body2_widest * zox_getv(terrain, Scale1), bodies, body2_most);
    int count = 0;
    for (int i = 0; i < looked; i++) {
        const float2 to = float2_sub(zox_getv(bodies[i], Position2), at);
        const float distance = float2_length(to), body = body2_radius(world, bodies[i]);
        const byte before = distance <= body || to.x * way.x + to.y * way.y >= least * distance;
        if (distance <= range + body && before && body2_hurts(world, user, bodies[i])) {
            found[count++] = (melee_found) { bodies[i],
                distance > 0 ? (float3) { to.x / distance, to.y / distance, 0 } : (float3) { way.x, way.y, 0 } };
        }
    }
    return count;
}

// a strike's: some in its range (SkillCount) at random, none twice
static int find_strikes2(ecs* world, entity skill, entity user, melee_found* found) {
    const entity terrain = zox_get_link(world, user, TerrainLink);
    if (!zox_valid(terrain)) {
        return 0;
    }
    const float2 at = zox_getv(user, Position2);
    const float range = zox_getv(skill, SkillRange);
    entity bodies[body2_most];
    const int looked = find_bodies2_near(world, terrain, at, range, bodies, body2_most);
    int count = 0;
    for (int i = 0; i < looked; i++) {
        if (float2_distance(zox_getv(bodies[i], Position2), at) <= range && body2_hurts(world, user, bodies[i])) {
            found[count++] = (melee_found) { bodies[i], float3_zero };
        }
    }
    const int most = int_min(count, zox_has(skill, SkillCount) ? int_max(1, zox_getv(skill, SkillCount)) : 1);
    for (int i = 0; i < most; i++) {
        const int j = i + zox_rand() % (count - i);
        const melee_found picked = found[j];
        found[j] = found[i];
        found[i] = picked;
    }
    return most;
}

// a 2D melee skill as it's drawn, its picture (FlowGroupLink) over its SwingTime
static void spawn_swing2_at(ecs* world, entity skill, float2 at, float turn, float scale) {
    const entity group = zox_get_link(world, skill, FlowGroupLink);
    if (!zox_valid(group)) {
        return;
    }
    zox_instance(prefab_swing2);
    zox_setv(e, Position2, at);
    zox_setv(e, Rotation2, turn);
    zox_setv(e, Scale1, scale);
    zox_setv(e, DestroyInTime, zox_getv(skill, SwingTime));
    add_flow_player(world, e, group);
    show_flow(world, e, zox_get_child_by_id(world, group, zox_id(Flow)), 0);
}

// a swing round its user, its top the way it faces
static void spawn_swing2(ecs* world, entity skill, entity user) {
    spawn_swing2_at(world, skill, zox_getv(user, Position2), zox_getv(user, Rotation2), zox_getv(skill, SkillRange) * 2);
}

// a strike down onto one, its picture's foot there
static void spawn_strike2(ecs* world, entity skill, entity hit) {
    const float scale = zox_getv(skill, SkillRange) * 0.7f;
    const float2 at = zox_getv(hit, Position2);
    spawn_swing2_at(world, skill, (float2) { at.x, at.y + scale * 0.45f }, -90 * degrees_to_radians, scale);     // upright, 0 has its top to the right
}
