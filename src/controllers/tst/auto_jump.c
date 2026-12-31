// tst: auto_jump, with the Auto Jump setting on, a player walking into a one block step jumps up onto it
//  (controllers3/sys/auto_jump.c, step_ahead)
//  - the engine's own: a character on land built by hand (spawn_gate.c) with a step of two solid blocks a block (a metre) high along +x,
//    its velocity set along +x as a walk would (as doorway does), the real spawn, physics and auto jump systems, the player set playing with its character free
//  - it climbed: its feet a block higher, past the step's near side
//  - zox_tst_auto_jump_feet: the block a character stands in, for the walk tests
//  - run: bash bsh/tst.sh auto_jump
static inline int3 zox_tst_auto_jump_feet(ecs* world, entity character, float scale) {
    const float3 p = zox_getv(character, Position3D);
    const float3 b = zox_getv(character, Bounds3D);
    return real_position_to_block_position((float3) { p.x, p.y - b.y + scale * 0.5f, p.z }, scale);
}

#define zox_tst_aj_step_x 2
static entity zox_tst_aj_realm, zox_tst_aj_game, zox_tst_aj_camera, zox_tst_aj_player;
static byte zox_tst_aj_stage = 0;
static float zox_tst_aj_start_y = 0, zox_tst_aj_y = 0, zox_tst_aj_x = 0;

static float zox_tst_aj_rise = 0;       // its fastest way up

byte zox_tst_auto_jump_ready(ecs* world) {
    zox_tst_step(1.0 / 60);
    if (fabs(zox_delta_time - 1.0 / 60) > 1e-9) {
        return 0;
    }
    zox_tst_progress(zox_tst_aj_stage);
    if (zox_tst_aj_stage == 0) {
        // blocks a metre tall: a half metre step the body climbs by itself (physics3_step_up)
        zox_tst_psg_scale = 1;
        zox_tst_player_spawn_land(world, &zox_tst_aj_realm, &zox_tst_aj_game, &zox_tst_aj_player, &zox_tst_aj_camera);
        zox_tst_aj_stage++;
        return 0;
    }
    const entity character = zox_get_link(world, zox_tst_aj_player, CharacterLink);
    const float scale = zox_getv(zox_tst_psg_terrain, BlockScale);
    if (zox_tst_aj_stage == 1) {
        zox_tst_waiting = zox_valid(character) ? "the character to be grounded" : "the character to spawn";
        if (!zox_valid(character) || !zox_has(character, Grounded) || zox_getv(character, Grounded) != ground_state_grounded) {
            return 0;
        }
        // a step a block high two blocks along +x, the player at the near end of the floor in the middle of it
        const chunk_voxels voxels = chunk_voxels_of(world, zox_tst_psg_chunk);
        for (byte x = zox_tst_aj_step_x; x < 4; x++) {
            for (byte z = 0; z < 4; z++) {
                set_chunk_voxel(voxels, 2, (byte3) { x, 1, z }, zox_get(zox_tst_aj_realm, BlockLinks)->value[0], 0);
            }
        }
        float3 position = zox_getv(character, Position3D);
        position.x = 0.5f * scale;
        position.z = 2.5f * scale;
        zox_setv(character, Position3D, position);
        zox_setv(character, Velocity3D, float3_zero);
        // playing, as the player states leave it: its character free to move
        zox_setv(zox_tst_aj_player, PlayerState, zox_player_state_playing);
        zox_remove(character, DisableMovement);
        auto_jump = 1;
        zox_tst_aj_start_y = position.y / scale;
        zox_tst_aj_stage++;
        return 0;
    }
    zox_tst_waiting = "the player to walk up the step";
    float3 velocity = zox_getv(character, Velocity3D);
    velocity.x = 1.5f;
    velocity.z = 0;
    zox_setv(character, Velocity3D, velocity);
    zox_tst_aj_y = zox_getv(character, Position3D).y / scale;
    zox_tst_aj_x = zox_getv(character, Position3D).x / scale;
    zox_tst_aj_rise = float_max(zox_tst_aj_rise, zox_getv(character, Velocity3D).y);
    return zox_tst_aj_x > zox_tst_aj_step_x + 0.5f;
}

void zox_tst_auto_jump_check(ecs* world) {
    (void) world;
    auto_jump = 0;
    zox_tst_psg_scale = 0.5f;
    zox_log("[tst] auto_jump: from y [%.2f] to [%.2f] blocks, x [%.2f], the step at x [%i], up at most [%.2f] m/s",
        zox_tst_aj_start_y, zox_tst_aj_y, zox_tst_aj_x, zox_tst_aj_step_x, zox_tst_aj_rise);
    zox_tst_check(zox_tst_aj_stage == 2, "the test stopped at stage [%i]", zox_tst_aj_stage);
    zox_tst_check(zox_tst_aj_rise > 2, "the player never jumped at the step, its fastest way up [%.2f]", zox_tst_aj_rise);
    zox_tst_check(zox_tst_aj_y - zox_tst_aj_start_y > 0.8f, "didn't climb the step, up [%.2f] blocks", zox_tst_aj_y - zox_tst_aj_start_y);
    zox_tst_check(zox_tst_aj_x > zox_tst_aj_step_x, "stuck at x [%.2f], the step's at [%i]", zox_tst_aj_x, zox_tst_aj_step_x);
    zox_delete(zox_tst_aj_game);
    zox_delete(zox_tst_aj_camera);
    zox_delete(zox_tst_aj_realm);
}

void zox_tsts_auto_jump(ecs* world) {
    (void) world;
    zox_tst_add("auto_jump", zox_tst_auto_jump_ready, zox_tst_auto_jump_check, 10);
    zox_tst_set_setup("auto_jump", NULL, 1);
}
