#include "setting.c"
#include "settings.c"

entity prefab_setting;
entity prefab_settings;

void spawn_prefabs_settings(ecs *world) {
    prefab_setting = spawn_prefab_setting(world);
    prefab_settings = spawn_prefab_settings(world);
}
