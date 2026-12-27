// a player's character: what a module needs of it the module adds itself, in its own import (its inventory, actionbar,
//  skillbook, controls), after this
entity prefab_character3_player;

entity spawn_prefab_character3_player(ecs* world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("character3_player");
    zox_set_persistent_name(world, e, "character3_player");   // its saved characters name it (saves: a prefab's path)
    zox_add(e, PlayerCharacter);
    zox_setv(e, FlyMode, 0);
    zox_add(e, BlockSoundTrigger);
    zox_add(e, Footsteps);
    zox_setv(e, FootstepDistance, 0);
    zox_add(e, Saver);
    zox_setv(e, SavedPlace, float4_zero);    // where its journal last heard it was (sys/saving.c)
    zox_add(e, SaveIdentify);    // instances get their persistent ID (saves/sys/identify.c)
    return e;
}
