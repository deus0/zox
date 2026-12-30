// a 2D one's senses, seen from above: its cone's the way its picture faces, its distances its terrain's tiles

typedef struct {
    float2 position, forward;
    float sight, cone, hearing, tile;
    entity terrain;
} sense_by2;

static inline sense_by2 sense_by2_of(ecs* world, float2 position, float turn, float sight, float cone, float hearing, entity terrain) {
    return (sense_by2) { position, { cosf(turn), -sinf(turn) }, sight, cone, hearing, zox_valid(terrain) ? zox_getv(terrain, Scale1) : 1, terrain };
}

static inline sense_got sense2(ecs* world, const sense_by2* by, float2 position, float2 velocity, float light) {
    const float2 to = { (position.x - by->position.x) / by->tile, (position.y - by->position.y) / by->tile };
    const float distance = float2_length(to);
    const float ahead = distance > 0 ? (to.x * by->forward.x + to.y * by->forward.y) / distance : 1;
    const sense_got got = sense_plain(distance, ahead, by->sight, by->cone, by->hearing, light, float2_length(velocity) / by->tile / walk_tiles2);
    return got.seen > 0 && !tile_line_clear(world, by->terrain, by->position, position) ? (sense_got) { 0, got.heard } : got;
}
