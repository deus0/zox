// tst: player_parts, a player's character has each part its modules add to its prefab (prefab_character3_player), once
//  - an instance of it: a slot manager each for its actionbar, items, skills and crafting, their slots with it, and one body
//  - what picks up, saves and takes a player's uses is on it
//  - run: bash bsh/tst.sh player_parts
static void zox_tst_player_parts_check(ecs* world) {
    const entity e = zox_ins(world, prefab_character3_player);
    const struct { const char* name; entity kind; uint slots; } managers[] = {
        { "actionbar", zox_id(Actionbar), 10 }, { "inventory", zox_id(Inventory), 16 },
        { "skillbook", zox_id(Skillbook), 16 }, { "crafting", zox_id(Craftspace), 10 },
    };
    for (uint i = 0; i < sizeof(managers) / sizeof(*managers); i++) {
        const uint count = zox_get_children_count_by_id(world, e, managers[i].kind);
        const entity manager = zox_get_child_by_id(world, e, managers[i].kind);
        const uint slots = manager ? zox_get_children_count_by_id(world, manager, zox_id(Slot)) : 0;
        zox_tst_check(count == 1 && slots == managers[i].slots, "[%u] [%s] with [%u] slots, expected 1 with [%u]", count,
            managers[i].name, slots, managers[i].slots);
    }
    const uint bodies = zox_get_children_count_by_id(world, e, zox_id(Body));
    zox_tst_check(bodies == 1, "[%u] body slots, expected 1", bodies);
    zox_tst_check(zox_has(e, PickUpperer) && zox_has(e, SphereRadius) && zox_has(e, Saver) && zox_has(e, TriggerActionB) &&
        zox_has(e, BattleTime) && zox_has(e, GizmoOwner) && zox_has(e, FlyMode), "a part of it is missing");
    zox_delete(e);
}
