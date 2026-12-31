#include "streamer.c"

// the camera (a player with no screen, their own streamer) starts where the player's character is (or will spawn), its
//  terrain streams in around it
void game_start_camera_at(
    ecs* world,
    entity camera,
    entity terrain,
    float3 position,
    float3 euler,
    float4 rotation)
{
    byte terrain_depth = zox_getv(terrain, NodeDepth);
    float terrain_scale = zox_getv(terrain, BlockScale);
    byte terrain_chunk_length = octree_size(terrain_depth);
    int chunk_position_y = real_position_to_chunk_position1(
        position.y,
        terrain_chunk_length,
        terrain_scale);
    const sbyte height = (sbyte) world_height(world, terrain);
    if (!(chunk_position_y >= -height && chunk_position_y <= height)) {
        zox_logw("Player was out of Terrain Bounds on load");
        position.y = chunk_position_to_real_position1(
            (height - 1),
            terrain_chunk_length,
            terrain_scale);
    }
    int3 terrain_position = real_position_to_chunk_position(
        position,
        terrain_chunk_length,
        terrain_scale);
    int2 terrain_position2 = (int2) {
        terrain_position.x,
        terrain_position.z
    };
    zox_set(camera, Position3D, { position });
    if (zox_has(camera, Rotation3D)) {
        zox_set(camera, Euler, { euler });
        zox_set(camera, Rotation3D, { rotation });
    }
    zox_set_link(world, camera, StreamLink, terrain);
    zox_set(camera, StreamPosition, { terrain_position });
    zox_set(camera, StreamPosition2, { terrain_position2 });
    streamer_restream(world, camera);
    zox_add(camera, Stream2Dirty);
}

// what its journal needs last: its home from its player, and its place (physics moves it without telling)
//  - as a game starts saving (the game's leave), and as it unloads (a respawn)
void character_journal_last_state(ecs* world, entity character) {
    const entity player = zox_get_link(world, character, PlayerLink);
    if (zox_valid(player) && zox_has(player, HomePosition)) {
        zox_setv(character, HomePosition, zox_getv(player, HomePosition));
    } else if (zox_has(character, HomePosition)) {
        zox_remove(character, HomePosition);
    }
    if (zox_has(character, Position2)) {
        zox_modified(character, Position2);
        zox_modified(character, Rotation2);
        return;
    }
    zox_modified(character, Position3D);
    zox_modified(character, Rotation3D);
}
