static void npc_kinds_made(iter* it) {
    zox_sys_world();
    zox_enable(zox_id(npc_kinds_share_system));
}

// all of it is here (Loading goes)
static void npc_copy_came(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (share_is_copy(world, e)) {
            npc_copy_ready(world, e);
        }
    }
}

// it stops where it died, as death_system has it where it lives
static void npc_copy_died(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        if (share_is_copy(world, it->entities[i])) {
            movement_lock(world, it->entities[i], movement_lock_dead);
        }
    }
}

static void npc_copy_is_ours(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        npc_copy_taken(world, it->entities[i]);
    }
}

void zox_events_npccopies(ecs* world) {
    zox_observe(npc_kinds_made, EcsOnRemove, [none] characters.GenerateCharacters);
    zox_observe(npc_copy_came, EcsOnRemove, [none] core.Loading, [in] npcs.NpcMade);
    zox_on_add(npc_copy_died, [none] core.Dead, [none] npcs.NpcMade);
    zox_on_add(npc_copy_is_ours, [none] sharing.ShareTaken, [none] npcs.NpcMade);
}
