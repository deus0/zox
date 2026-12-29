#include "town.c"
#include "home.c"
#include "elder_house.c"
#include "shop.c"
#include "portal_house.c"
entity prefab_town;
entity prefab_home;
entity prefab_elder_house;
entity prefab_shop;
entity prefab_portal_house;

void zox_define_prefabs_towns(ecs* world) {
    if (prefab_tunk2) {
        zox_set(prefab_tunk2, TownMap, { 0 });
    }
    prefab_town = spawn_prefab_town(world);
    prefab_home = spawn_prefab_home(world);
    prefab_elder_house = spawn_prefab_elder_house(world);
    prefab_shop = spawn_prefab_shop(world);
    prefab_portal_house = spawn_prefab_portal_house(world);
}
