const float talk_follow_distance = 0.9f;

// a dialogue starts: an npc a player talks to turns to it and keeps close
static void npc_talk_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity player = get_speaker_a(world, e), npc = get_speaker_b(world, e);
        if (zox_valid(npc) && zox_has(npc, Npc) && zox_valid(zox_get_link(world, player, PlayerLink))) {
            follow_target(world, npc, player, talk_follow_distance);
        }
    }
}

// it ends, the npc goes its own way again
static void npc_talk_end_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity npc = get_speaker_b(world, e);
        if (zox_valid(npc) && zox_has(npc, Npc)) {
            unfollow(world, npc);
        }
    }
}
