// how clearly one's sensed, from plain values: 1 beside them, to 0 as far as they can or past it

// gives someone senses. Night is dark to them by their realm's sky (SkyTint, sky/sys/camera_sky.c)
void senses_add(ecs* world, entity e, float sight, float cone, float hearing) {
    zox_setv(e, SightDistance, sight);
    zox_setv(e, SightCone, cone);
    zox_setv(e, HearingDistance, hearing);
    zox_setv(e, SkyTint, float3_one);
}

// the light on one who's looked at, 0 to 1: the sky's that reaches them by how bright the sky is, or the blocks' round them
static inline float sense_light(float sky, float blocks, float3 tint) {
    const float day = float_max(tint.x, float_max(tint.y, tint.z));
    return clampf(float_max(sky * day, blocks), 0, 1);
}

// seen by how far, which way (the cosine from ahead) and the light on them; what's in the way is asked for apart, it's dear
static inline float sense_sight(float distance, float ahead, float sight, float cone, float light) {
    if (distance <= sense_close) {
        return 1;
    }
    const float reach = sight * (sense_dark + (1 - sense_dark) * light);
    return ahead < cone || distance >= reach ? 0 : 1 - distance / reach;
}

// heard by how far and how fast they go (pace: 1 a run, the loudest): whoever stands still isn't
static inline float sense_hearing(float distance, float pace, float hearing) {
    const float reach = hearing * float_min(1, pace);
    return distance >= reach ? 0 : 1 - distance / reach;
}

// which way and how far a sensed thing is from someone: metres east, up and north of them
static inline float3 sensed_from(ecs* world, entity sensed, float3 position) {
    return float3_sub(zox_getv(sensed, Position3D), position);
}

// one who senses, one who may be sensed: their values as read this frame
typedef struct {
    float3 eye, forward, tint;
    float sight, cone, hearing;
    entity terrain;
} sense_by;
typedef struct {
    float3 position;
    float speed, light;
} sense_of;
typedef struct {
    float seen, heard;      // how clearly each, 0 not
} sense_got;

// what's got of one, with nothing in the way
static inline sense_got sense_plain(float distance, float ahead, float sight, float cone, float hearing, float light, float pace) {
    const float seen = sense_sight(distance, ahead, sight, cone, light), heard = sense_hearing(distance, pace, hearing);
    return (sense_got) { seen > sense_least ? seen : 0, heard > sense_least ? heard : 0 };
}

// how fast over the ground
static inline float sense_speed(float3 velocity) {
    return sqrtf(velocity.x * velocity.x + velocity.z * velocity.z);
}

static inline sense_by sense_by_of(float3 position, float4 rotation, float3 bounds, float sight, float cone, float hearing, float3 tint,
    entity terrain)
{
    position.y += sense_eye_height * bounds.y;
    return (sense_by) { position, quaternion_to_normal(rotation), tint, sight, cone, hearing, terrain };
}

static inline sense_got sense(ecs* world, const sense_by* by, const sense_of* of) {
    float3 to = float3_sub(of->position, by->eye);
    to.y = 0;
    const float distance = float3_length(to);
    const float ahead = distance > 0 ? float3_dot(by->forward, float3_scale(to, 1 / distance)) : 1;
    sense_got got = sense_plain(distance, ahead, by->sight, by->cone, by->hearing, of->light, of->speed / max_velocity3D.y);
    if (got.seen > 0 && !sense_line_clear(world, by->terrain, by->eye, of->position)) {
        got.seen = 0;
    }
    return got;
}
