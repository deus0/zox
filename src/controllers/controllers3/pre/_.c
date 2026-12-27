// a player's character's controls
void spawn_prefabs_controllers3(ecs *world) {
    const entity e = prefab_character3_player;
    zox_setv(e, Movement3, float3_zero);
    zox_setv(e, TriggerActionB, 0);
    zox_setv(e, TriggerActionE, 0);
    if (auto_player) {
        set_character3_npc(world, e, 1);
    }
}
