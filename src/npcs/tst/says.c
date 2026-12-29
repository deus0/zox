// tst: npc_says, what the npc view says of an npc is what it's up to (ai/dbg/says.c, npcs/dbg/says.c)
//  - bare, on npc_homes' ground: one off home at dusk, one in a fight, a coward running from one, one that follows, one that waits
//    for who's in its way. Each does it by its own systems, only the waiting is set
//  - run: bash bsh/tst.sh npc_says
enum { says_home, says_fights, says_flees, says_follows, says_waits, says_npcs };
static entity zox_tst_says_npc[says_npcs], zox_tst_says_foe, zox_tst_says_friend;
static byte zox_tst_says_stage;

static const struct { byte npc; const char* name, *said; } zox_tst_says_lines[] = {
    { says_home, "does", "on its way" }, { says_home, "why", "home for the night" }, { says_home, "home", "hut, 7 m off, bed 1/1" },
    { says_fights, "does", "fights" }, { says_fights, "why", "Grub is its foe" }, { says_fights, "to", "Grub, 5 m off" },
    { says_flees, "does", "flees" }, { says_flees, "why", "a coward, from Grub" },
    { says_follows, "does", "goes along" }, { says_follows, "to", "Dave, 3 m off" }, { says_follows, "sees", "-" },
    { says_waits, "does", "wanders" }, { says_waits, "round", "waits for Dave" }
};

static entity zox_tst_says_someone(ecs* world, const char* name, float2 at) {
    const entity e = zox_new();
    zox_add(e, Character);
    zox_set(e, ZoxName, { 0 });
    snprintf(zox_getm(e, ZoxName)->value, ZoxName_length, "%s", name);
    zox_setv(e, Position3D, zox_tst_homes_stand(at));
    zox_setv(e, Bounds3D, ((float3) { 0.3f, 0.4f, 0.3f }));
    zox_setv(e, Velocity3D, float3_zero);
    return e;
}

static byte zox_tst_says_is(ecs* world, byte npc, byte behaviour) {
    return zox_getv(zox_tst_says_npc[npc], Behaviour) == behaviour;
}

static byte zox_tst_says_ready(ecs* world) {
    zox_tst_progress(zox_tst_says_stage);
    entity* npcs = zox_tst_says_npc;
    switch (zox_tst_says_stage) {
        case 0:
            zox_tst_homes_begin(world);
            zox_tst_homes_clock(world, 0.85f);
            zox_tst_says_foe = zox_tst_says_someone(world, "grub", (float2) { 20.5f, 1.5f });
            zox_tst_says_friend = zox_tst_says_someone(world, "dave", (float2) { 26.5f, 13.5f });
            npcs[says_home] = zox_tst_homes_npc[0];
            for (byte i = says_fights; i < says_npcs; i++) {
                npcs[i] = zox_tst_homes_villager(world, (float2[]) { { 0 }, { 25.5f, 1.5f }, { 17.5f, 1.5f }, { 29.5f, 13.5f }, { 26.5f, 14.7f } }[i]);
                npc_keep(world, npcs[i]);
            }
            for (byte i = says_fights; i <= says_flees; i++) {
                zox_set_link(world, npcs[i], AttackerLink, zox_tst_says_foe);
                zox_setv(npcs[i], CombatState, zox_combat_battle);
            }
            zox_add(npcs[says_flees], Coward);
            follow_target(world, npcs[says_follows], zox_tst_says_friend, 0);
            zox_set(npcs[says_waits], WayRound, { .slowed = 1, .waited = 0.5f });
            zox_setv(npcs[says_waits], TargetPosition, zox_tst_homes_stand((float2) { 26.5f, 10.5f }));
            break;
        case 1:
            zox_tst_waiting = "each at it";
            if (!zox_tst_says_is(world, says_home, zox_behaviour_path) || !zox_tst_says_is(world, says_fights, zox_behaviour_attack) ||
                !zox_tst_says_is(world, says_flees, zox_behaviour_flee) || !zox_tst_says_is(world, says_follows, zox_behaviour_follow))
            {
                return 0;
            }
            return 1;
    }
    zox_tst_says_stage++;
    return 0;
}

static void zox_tst_says_check(ecs* world) {
    for (uint i = 0; i < sizeof(zox_tst_says_lines) / sizeof(*zox_tst_says_lines); i++) {
        char text[npc_says_length], line[npc_says_length + 32];
        npc_says(world, zox_tst_says_npc[zox_tst_says_lines[i].npc], text, sizeof(text));
        snprintf(line, sizeof(line), "%-*s%s", npc_says_head, zox_tst_says_lines[i].name, zox_tst_says_lines[i].said);
        const char* at = strstr(text, line);
        zox_tst_check(at && (at == text || at[-1] == '\n') && (at[strlen(line)] == '\n' || !at[strlen(line)]), "not [%s] of one that's\n%s", line, text);
    }
    zox_log("[tst] npc_says: [%i] lines asked for", (int) (sizeof(zox_tst_says_lines) / sizeof(*zox_tst_says_lines)));
    for (byte i = 0; i < says_npcs; i++) {
        zox_delete(zox_tst_says_npc[i]);
    }
    const entity rest[] = { zox_tst_says_foe, zox_tst_says_friend, zox_tst_homes_player, zox_tst_homes_town, zox_tst_homes_chunk[0],
        zox_tst_homes_chunk[1], zox_tst_homes_terrain, zox_tst_homes_realm };
    for (uint i = 0; i < sizeof(rest) / sizeof(*rest); i++) {
        zox_delete(rest[i]);
    }
}
