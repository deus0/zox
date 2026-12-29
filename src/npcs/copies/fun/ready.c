// a copy that came, set up as its kind's spawn does, from its seed and its levels (sys/spawn.c). One that was dead already isn't seen
static void npc_copy_ready(ecs* world, entity e) {
    const entity kind = zox_getp(world, e), realm = zox_valid(kind) ? zox_get_parent(world, kind) : 0;
    if (!zox_valid(realm)) {
        zox_loge("an npc came of a kind that's in no realm here");
        return;
    }
    const uint2 made = zox_getv(e, NpcMade);
    char name[64];
    setup_character3(world, e, kind, realm, zox_get_link(world, realm, TerrainLink), made.x, 0, zox_has(e, Dead),
        zox_getv(e, Position3D), zox_getv(e, Rotation3D), npc_own_name(world, kind, made.x, name, sizeof(name)));
    movement_lock(world, e, npc_spawn_movement_locks(world, e));
    if (made.y) {
        zox_setv(e, LevelsRaise, made.y);
    }
    mesh_fade_in(world, e);
}
