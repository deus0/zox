entity prefab_pickup;
entity prefab_pickup_basic;
entity prefab_pickup2;      // prefab_pickup's 2D twin
#include "pickup.c"

void spawn_prefabs_pickups(ecs *world) {
    prefab_pickup_basic = spawn_prefab_pickup(
        world,
        prefab_cube);
    /*if (zox_disable_textured_items) {
        prefab_pickup = spawn_prefab_pickup(
            world,
            prefab_cube);
    } else {
        prefab_pickup = spawn_prefab_pickup(
            world,
            prefab_cube_textured);
    }*/
    prefab_pickup = spawn_prefab_pickup(
        world,
        prefab_position3_rotation);
    prefab_pickup2 = spawn_prefab_pickup2(world);
    // a player picks up what it touches
    zox_add(prefab_character3_player, PickUpperer);
    zox_add(prefab_character3_player, SphereCollider);
    zox_setv(prefab_character3_player, SphereRadius, player_pickup_radius);
    zox_setv(prefab_character3_player, CollisionDisabled, 0);
}
