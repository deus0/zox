// --block-shot <folder>:<names>[:use]: pictures of blocks in a world, then quits (bsh/tools/block_shot.sh, with --autostart)
//  - names: a list ("stalks,debris"), the realm's blocks taken in turn over a patch on a floor over its player
//  - use: one of each in a row, used as a player does (block_use: a chest or door opens): before, half way and after
#define block_shot_wait 18.0        // seconds till its chunks have settled
#define block_shot_most 240.0       // then it gives up
#define block_shot_kinds 16

typedef struct {
    char out[200];
    char names[200];
    char use[8];
    byte stage;             // 0 a floor to build, 1 blocks to place, then a picture each, last to quit
    double time;            // its stage's start
    int3 floor;
} BlockShot;
zoxc_custom(BlockShot);

// seconds before each picture, the first's once it's settled
static const double block_shot_times[] = { block_shot_wait, 0.2, 2 };

static byte block_shot_value(ecs* world, entity realm, const char* name) {
    const BlockLinks* blocks = zox_get(realm, BlockLinks);
    for (int i = 0; i < blocks->length; i++) {
        const entity e = blocks->value[i];
        if (zox_valid(e) && zox_has(e, ZoxName) && !strcmp(zox_getv(e, ZoxName), name)) {
            return zox_getv(e, BlockIndex);
        }
    }
    zox_loge("[block_shot] the realm has no [%s]", name);
    return 0;
}

static byte block_shot_values(ecs* world, const BlockShot* shot, entity realm, byte* values) {
    byte count = 0;
    char names[200];
    snprintf(names, sizeof(names), "%s", shot->names);
    for (char* rest = names, *name; count < block_shot_kinds && (name = strtok_r(rest, ",", &rest));) {
        const byte value = block_shot_value(world, realm, name);
        if (value) {
            values[count++] = value;
        }
    }
    return count;
}

static inline int3 block_shot_row(const BlockShot* shot, int i, int count) {
    return int3_add(shot->floor, (int3) { i * 3 - (count - 1) * 3 / 2, 1, 0 });
}

static void block_shot_place(ecs* world, const BlockShot* shot, entity terrain) {
    const entity realm = zox_get_parent(world, terrain);
    byte values[block_shot_kinds];
    const byte count = block_shot_values(world, shot, realm, values);
    for (int i = 0; count && i < (shot->use[0] ? count : 35); i++) {
        const int3 at = shot->use[0] ? block_shot_row(shot, i, count) : int3_add(shot->floor, (int3) { i % 7 - 3, 1, i / 7 - 2 });
        const byte value = values[i % count];
        const byte data = zox_has(realm_voxel_block(world, realm, value), BlockFacing) ? 1 : 0;   // its front the camera's side, +z
        multi_block_place(world, terrain, realm, at, value, 0, data);
    }
}

// its player stands behind the camera: a chest shuts out of reach
static void block_shot_use(ecs* world, const BlockShot* shot, entity character, entity terrain) {
    const entity realm = zox_get_parent(world, terrain);
    byte values[block_shot_kinds];
    const byte count = block_shot_values(world, shot, realm, values);
    const float3 at = float3_add(int3_to_float3(shot->floor), (float3) { 0.6f, 1, 3.4f });
    zox_setv(character, Position3D, float3_add(float3_scale(at, zox_getv(terrain, BlockScale)), (float3) { 0, zox_getv(character, Bounds3D).y, 0 }));
    for (int i = 0; i < count; i++) {
        if (!block_use(world, character, terrain, realm, block_shot_row(shot, i, count))) {
            zox_logw("[block_shot] block [%i] of [%s] can't be used", i + 1, shot->names);
        }
    }
}

static void block_shot_step(ecs* world, BlockShot* shot, entity player, entity character, entity terrain) {
    const double now = zox_current_time;
    const byte pictures = shot->use[0] ? 3 : 1;
    if (shot->stage < 2) {
        if (shot->stage ? terrain_voxel_at(world, terrain, shot->floor) != 0 : view_floor_build(world, character, terrain, &shot->floor)) {
            if (shot->stage) {
                block_shot_place(world, shot, terrain);
            }
            shot->time = now;
            shot->stage++;
        }
        return;
    }
    const byte picture = shot->stage - 2;
    if (picture == pictures) {
        engine_end();
        return;
    }
    view_floor_camera(world, player, terrain, shot->floor, shot->use[0] ? (float3) { 0.5f, 1.2f, 2.6f } : (float3) { 0.6f, 2.2f, 4.2f });
    if (now - shot->time < block_shot_times[picture]) {
        return;
    }
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), shot->use[0] ? "%s/%s_%i.bmp" : "%s/%s.bmp", shot->out,
        shot->names, picture + 1);
    if (shot->use[0] && !picture) {
        block_shot_use(world, shot, character, terrain);
    }
    shot->stage++;
    shot->time = now;
}

void block_shot_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(BlockShot);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(BlockShot, shot);
        const entity player = zox_players[0];
        const entity character = zox_valid(player) ? zox_get_link(world, player, CharacterLink) : 0;
        const entity terrain = zox_valid(character) ? zox_get_link(world, character, TerrainLink) : 0;
        if (zox_current_time > block_shot_most) {
            zox_loge("[block_shot] gave up");
            engine_end();
        } else if (zox_valid(terrain) && !zox_screenshot_request[0]) {
            block_shot_step(world, shot, player, character, terrain);
        }
    }
    zox_sys_on_end();
} zoxd_system(block_shot_system);
