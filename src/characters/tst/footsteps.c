// tst: footsteps, the player walking on the ground plays footsteps (characters/jump/sys/footsteps.c)
//  - a character (characters/tst/character.c) on a brick floor in an air chunk (no game, no player), pushed along (its
//    velocity, as if walking) until two footsteps played (a 3s cap), it's grounded
//  - its FootstepDistance adds up and footsteps play, the block underfoot's hit sound (doc/sounds.md)
//  - run: bash bsh/tst.sh footsteps
double zox_tst_footsteps_start = 0;
uint zox_tst_footsteps_before = 0;
#define zox_tst_footsteps_seconds 3.0

byte zox_tst_footsteps_floor = 0;

byte zox_tst_footsteps_ready(ecs* world) {
    // a brick floor in an all air chunk (air_chunk.c), then a character on it (character.c): no game, no player
    const entity chunk = zox_tst_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    if (!zox_tst_footsteps_floor) {
        const entity bricks = zox_tst_air_block(world, zox_id(BlockBricks));
        link_hit_sound(world, bricks, zox_tst_world_realm, &hit_sound_stone);
        VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
        for (int x = 1; x <= 14; x++) for (int z = 1; z <= 14; z++) {
            a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = zox_getv(bricks, BlockIndex), .position = (byte3) { x, 3, z } });
        }
        zox_tst_footsteps_floor = 1;
        return 0;
    }
    // the floor in the chunk's voxels, its update done
    zox_tst_waiting = "the brick floor to be built";
    const byte brick = zox_getv(zox_tst_air_block(world, zox_id(BlockBricks)), BlockIndex);
    if (zox_has(chunk, ChunkUpdate)) {
        return 0;
    }
    for (byte x = 1; x <= 14; x++) for (byte z = 1; z <= 14; z++) {
        if (zox_tst_chunk_voxel(world, chunk, (byte3) { x, 3, z }) != brick) {
            return 0;
        }
    }
    const entity character = zox_tst_body_ready(world, zox_tst_world_terrain, zox_tst_air_position(world, chunk, (float3) { 2, 5, 7 }));
    if (!character) {
        return 0;
    }
    if (!zox_has(character, Footsteps)) {
        zox_add(character, Footsteps);
        zox_setv(character, FootstepDistance, 0);
    }
    // landed first
    if (!zox_tst_footsteps_start && zox_getv(character, Grounded) != ground_state_grounded) {
        zox_tst_waiting = "the character to land on the floor";
        return 0;
    }
    if (!zox_tst_footsteps_start) {
        zox_tst_footsteps_start = zox_current_time;
        zox_tst_footsteps_before = zox_footsteps_played;
    }
    zox_tst_waiting = "the character to walk";
    float3 velocity = zox_getv(character, Velocity3D);
    if (zox_footsteps_played - zox_tst_footsteps_before >= 2 || zox_current_time - zox_tst_footsteps_start >= zox_tst_footsteps_seconds) {
        velocity.x = 0;
        zox_setv(character, Velocity3D, velocity);
        zox_tst_waiting = "the walked character grounded again";
        return zox_getv(character, Grounded) == ground_state_grounded;
    }
    // walking: a steady push along x, the ground's friction would stop a single one
    velocity.x = 1.5f;
    zox_setv(character, Velocity3D, velocity);
    return 0;
}

void zox_tst_footsteps_check(ecs* world) {
    const entity character = zox_tst_body;
    const uint steps = zox_footsteps_played - zox_tst_footsteps_before;
    const float3 at = zox_getv(character, Position3D);
    zox_log("[tst] [metric] footsteps [%u] in [%.2fs], grounded [%i], at [%.2f %.2f %.2f]",
        steps, zox_current_time - zox_tst_footsteps_start, zox_getv(character, Grounded), at.x, at.y, at.z);
    zox_tst_check(zox_has(character, Footsteps), "the character has no Footsteps tag");
    zox_tst_check(zox_getv(character, Grounded) == ground_state_grounded, "the character walked off the fixture floor");
    zox_tst_check(steps >= 2, "only [%u] footsteps walking for up to [%.0fs]", steps, zox_tst_footsteps_seconds);
}

// tst: footsteps_no_blocks, a walker on a land with no blocks (a smooth one) counts its strides, with nothing underfoot to
//  sound: the block's size was read off the land and it crashed at the first step
//  - a bare walker on a bare land, only footsteps_system run on it
static entity zox_tst_smooth_walker = 0;

static byte zox_tst_footsteps_no_blocks_ready(ecs* world) {
    if (zox_tst_smooth_walker) {
        return 1;
    }
    const entity realm = zox_new(), e = zox_new();
    const BlockLinks blocks = { 0 };
    zox_set_ptr(realm, BlockLinks, blocks);
    zox_link(world, e, RealmLink, realm);
    zox_link(world, e, TerrainLink, zox_new());
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, Bounds3D, float3_single(0.5f));
    zox_setv(e, Velocity3D, ((float3) { 1, 0, 0 }));
    zox_setv(e, Grounded, ground_state_grounded);
    zox_setv(e, FootstepDistance, 0);
    zox_add(e, Footsteps);
    zox_tst_smooth_walker = e;
    return 0;
}

static void zox_tst_footsteps_no_blocks_check(ecs* world) {
    const entity e = zox_tst_smooth_walker;
    const float stride = footstep_stride * zox_getv(e, Bounds3D).y;
    zox_setv(e, FootstepDistance, stride);
    zox_run(world, zox_id(footsteps_system));
    const float left = zox_getv(e, FootstepDistance);
    zox_tst_check(left < stride, "a stride of [%.2f] wasn't counted, [%.2f] walked", stride, left);
}

void zox_tsts_footsteps(ecs* world) {
    zox_tst_add("footsteps_no_blocks", zox_tst_footsteps_no_blocks_ready, zox_tst_footsteps_no_blocks_check, 10);
    zox_tst_set_setup("footsteps_no_blocks", NULL, 1);
    zox_tst_add("footsteps", zox_tst_footsteps_ready, zox_tst_footsteps_check, 120);
    zox_tst_set_setup("footsteps", NULL, 1);
}
