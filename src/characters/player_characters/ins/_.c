// links a player's character to its player, realm and camera: a new one, or one its journal restored
void attach_character3_player(
    ecs *world,
    entity e,
    entity prefab,
    entity player,
    entity realm,
    entity terrain,
    lint seed,
    float3 position,
    float4 rotation,
    const char* name)
{
    entity camera = zox_get_link(world, player, CameraLink);
    byte render_disabled = 0;
    byte render_distance = 0;
    setup_character3(
        world,
        e,
        prefab,
        realm,
        terrain,
        seed,
        render_distance,
        render_disabled,
        position,
        rotation,
        name);
    zox_name("character3_player");
    // its bounds come from the body its parts make: a kind that makes none has its own already
    movement_lock(world, e, movement_lock_chunk | (zox_getv(prefab, GenerateCharacter) ? movement_lock_bounds : 0));
    zox_setv(e, AirTime, 0);     // a late jump off an edge, a heavier fall (jump/sys/weight.c)
    // Player
    zox_link(world, e, PlayerLink, player);
    // its camera, none with no screen
    if (zox_valid(camera)) {
        zox_setv(camera, Target, e);
        zox_add(camera, AttachDirty);
        zox_link(world, e, CameraLink, camera);
        zox_link(world, camera, CharacterLink, e);
    }
    // New links
    zox_link(world, e, Player, player);
    zox_link(world, player, CharacterLink, e);
}


entity spawn_character3_player(
    ecs *world,
    entity prefab,
    entity player,
    entity realm,
    entity terrain,
    lint seed,
    float3 position,
    float4 rotation,
    const char* name)
{
    zox_instance(prefab);
    attach_character3_player(world, e, prefab, player, realm, terrain, seed, position, rotation, name);
    return e;
}
