// a brain steers an npc along its way: to its next point, round what's in between, in place of npc_move_system
//  - it feels, 8: the next point's aside (right is more), ahead and near, what's in its way to its left, ahead and to its right, how
//    fast it goes, and how long it's got no nearer
//  - it does one of 4: goes on, turns left, turns right, waits. One that learns by what was picked, others by how likely each is, smoother
//  - rewarded for each metre it is nearer over what its last heading was good for, for turning to its point, less for pushing at a wall
//  - stuck for a while, npc_move_system has it till its next point
#define steer_feels_aside 0.7854f   // 45 degrees
#define steer_turns 2.5f            // radians a second
#define steer_turning 0.55f         // of its walk, as it turns
#define steer_slowest 0.25f         // of its walk, at its point
#define steer_stuck 3.0f            // seconds, felt in full
#define steer_nearer 0.1f           // metres, is getting nearer
#define steer_fair 0.75f            // of a step to there from how it faced: it is praised for more than that
#define steer_facing 0.4f           // metres nearer that turning to its point is as good as
enum { steer_goes, steer_left, steer_right, steer_waits };

static inline float steer_angle(float3 from, float3 to) {
    return atan2f(to.x * from.z - to.z * from.x, to.x * from.x + to.z * from.z);
}

static float3 steer_faces(const Rotation3D* rotation) {
    const float3 faces = float4_rotate_float3(rotation->value, (float3) { 0, 0, is_camera_positive_z ? 1 : -1 });
    return float3_normalize((float3) { faces.x, 0, faces.z });
}

// how much nearer it is than a frame ago, to the same point. Nothing kept but that
static float steer_progress(WaySteered* steered, float left, float3 point, float dt) {
    const byte same = float3_equals(steered->point, point);
    const float nearer = same ? steered->left - left : 0;
    if (!same || left < steered->nearest - steer_nearer) {
        steered->nearest = left;
        steered->stuck = 0;
    }
    steered->stuck += dt;
    steered->left = left;
    steered->point = point;
    return nearer;
}

// what its brain feels, and what it's praised for
static void steer_feel(ecs* world, entity brain, const float* felt, float reward) {
    const ordered_children neurons = zox_get_ordered_children(world, brain);
    for (int i = 0; i < steer_senses && i < neurons.length; i++) {
        zox_setm(neurons.value[i], NeuronSense, felt[i]);
    }
    zox_getm(brain, BrainReward)->value += reward;
}

// how much it does of each
static void steer_does(ecs* world, entity brain, float* does) {
    if (zox_has(brain, NeuronRate)) {
        const int action = zox_getv(brain, BrainAction);
        does[action >= 0 && action < 4 ? action : steer_goes] = 1;
        return;
    }
    const BrainChances* chances = zox_get(brain, BrainChances);
    for (int i = 0; i < 4 && i < chances->length; i++) {
        does[i] = chances->value[i];
    }
}

void steer_sense_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Bounds3D);
    zox_sys_in(Velocity3D);
    zox_sys_in(PathWaypoints);
    zox_sys_out(WaySteered);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Bounds3D, half);
        zox_sys_i(Velocity3D, velocity);
        zox_sys_i(PathWaypoints, points);
        zox_sys_o(WaySteered, steered);
        const entity terrain = zox_get_link(world, e, TerrainLink), brain = zox_get_link(world, e, SteerBrain);
        if (!zox_valid(terrain) || !zox_valid(brain) || !points->length || float3_length(steered->way) < 0.5f) {
            continue;
        }
        const float wide = (half->value.x + half->value.z) / 2;
        const float speed = character3_top_speed(world, e).y;
        const float3 to = { points->value[0].x - position->value.x, 0, points->value[0].z - position->value.z };
        const float left = float3_length(to), length = way_look;
        const float3 ways[3] = { way_turned(steered->way, -steer_feels_aside), steered->way, way_turned(steered->way, steer_feels_aside) };
        float frees[3] = { length, length, length };
        const WayLook look = { e, position->value, wide, speed, length };
        way_free_others(world, terrain, &look, ways, 3, frees);
        NaviReader reader = navi_reader(world, terrain);
        const int feet = navi_feet(position->value, half->value, reader.scale).y;
        for (byte k = 0; k < 3; k++) {
            frees[k] = float_min(frees[k], way_free_ground(&reader, position->value, feet, ways[k], wide * way_ground_wide, length));
        }
        const float nearer = steer_progress(steered, left, points->value[0], (float) zox_delta_time);
        const float angle = left > 0.01f ? steer_angle(steered->way, to) : 0;
        const float faces = cosf(angle), turned = nearer ? faces - steered->faced : 0;
        const float fair = nearer ? steered->faced * speed * (float) zox_delta_time * steer_fair : 0;
        steered->faced = faces;
        const float goes = float3_length((float3) { velocity->value.x, 0, velocity->value.z });
        const float felt[steer_senses] = { clampf(angle / 1.2f, -1, 1), cosf(angle), 1 - float_min(1, left / 2), 1 - frees[0] / length,
            1 - frees[1] / length, 1 - frees[2] / length, float_min(1, goes / speed), float_min(1, steered->stuck / steer_stuck) };
        const float pushes = frees[1] < 0.05f && goes < speed * 0.2f ? (float) zox_delta_time : 0;
        const byte helped = steered->stuck > steered->patience;     // the old way has it
        steer_feel(world, brain, felt, helped ? 0 : nearer - fair - pushes + turned * steer_facing);
    }
    zox_sys_on_end();
} zoxd_system(steer_sense_system);

void steer_move_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Behaviour);
    zox_sys_in(Rotation3D);
    zox_sys_in(PathWaypoints);
    zox_sys_out(WaySteered);
    zox_sys_out(MoveDirection);
    zox_sys_out(FaceDirection);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Behaviour, behaviour);
        zox_sys_i(Rotation3D, rotation);
        zox_sys_i(PathWaypoints, points);
        zox_sys_o(WaySteered, steered);
        zox_sys_o(MoveDirection, move);
        zox_sys_o(FaceDirection, face);
        const entity brain = zox_get_link(world, e, SteerBrain);
        if (behaviour->value != zox_behaviour_path || !points->length || !zox_valid(brain) || steered->stuck > steered->patience || float3_length(steered->way) < 0.5f) {
            steered->way = steer_faces(rotation);       // where it goes on from
            continue;
        }
        float does[4] = { 0 };
        steer_does(world, brain, does);
        steered->way = float3_normalize(way_turned(steered->way, (does[steer_right] - does[steer_left]) * steer_turns * (float) zox_delta_time));
        const float slows = clampf(steered->left, steer_slowest, 1);     // over its last metre, as npc_move_system does
        move->value = float3_scale(steered->way, (does[steer_goes] + (does[steer_left] + does[steer_right]) * steer_turning) * slows);
        face->value = steered->way;
    }
    zox_sys_on_end();
} zoxd_system(steer_move_system);
