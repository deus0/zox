// a character with a capsule for a collider and no body yet, walked at once: on a terrain, or with none on solid boxes (SolidBox) it stops at.
//  player: 0 for one its ai walks
entity spawn_walker(ecs* world, entity player, entity realm, entity terrain, float3 position, float radius, float height) {
    const lint seed = zox_getv(realm, Seed);
    const entity e = player ? spawn_character3_player(world, prefab_character3, player, realm, terrain, seed, position, quaternion_identity, "walker") :
        spawn_character3(world, prefab_character3, realm, terrain, seed, 0, 0, position, quaternion_identity, "walker");
    if (!terrain) {
        zox_link(world, e, ClockLink, realm);       // a terrain's else: stopped when the game is paused
    }
    zox_remove(e, DisableMovement);     // no chunks to wait for
    zox_remove(e, MovementLocks);
    if (player) {
        zox_add(e, PlayerCharacter);
    }
    zox_setv(e, Euler, float3_zero);
    zox_setv(e, FlyMode, 0);
    zox_setv(e, GenerateCharacter, 0);      // its body's made after, not from parts
    zox_setv(e, Bounds3D, ((float3) { radius, height / 2, 0.15f }));
    spawn_capsule_collider(world, e, radius, height, float3_zero);
    return e;
}

// a player's with a bear's body. faceless: no head is drawn, the camera is its eyes
entity spawn_capsule_walker(ecs* world, entity player, entity realm, entity terrain, float3 position, float radius, float height,
    color_rgb fur, byte faceless)
{
    const entity e = spawn_walker(world, player, realm, terrain, position, radius, height);
    spawn_capsule_body(world, e, height, 30, fur, faceless);
    return e;
}
