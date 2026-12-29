// tst: flow_play, players of one group each go their own way through its flows (sys/flow.c)
//  - one with a stride goes by how fast its player does, not at all when it's still; one with a rate by the time
//  - each shows the frame it's at; another flow is from its start, a name there's none of is the first flow
static entity flow_play_group, flow_play_players[3];

static byte zox_tst_flow_play_ready(ecs* world) {
    if (!flow_play_group) {
        flow_play_group = zox_new();
        entity frames[6];
        for (int i = 0; i < 6; i++) {
            frames[i] = zox_new();
        }
        spawn_flow(world, flow_play_group, "idle", 4, 0, frames, 2);
        spawn_flow(world, flow_play_group, "walk", 0, 2, frames + 2, 4);
        for (int i = 0; i < 3; i++) {
            flow_play_players[i] = zox_new();
            add_flow_player(world, flow_play_players[i], flow_play_group);
            play_flow(world, flow_play_players[i], i == 2 ? "swim" : "walk");
        }
        zox_setv(flow_play_players[0], FlowSpeed, 2);
        return 0;
    }
    zox_tst_waiting = "a walk to be past its middle";
    const float turn = zox_getv(flow_play_players[0], FlowTurn);
    return turn > 0.5f && turn < 0.95f;
}

static void zox_tst_flow_play_check(ecs* world) {
    const entity walker = flow_play_players[0], still = flow_play_players[1], idler = flow_play_players[2];
    const entity walk = find_flow(world, flow_play_group, "walk"), idle = find_flow(world, flow_play_group, "idle");
    const entity frame = zox_get(walk, AnimationLinks)->value[(int) (zox_getv(walker, FlowTurn) * 4)];
    zox_tst_check(zox_get_link(world, walker, FlowFrameLink) == frame, "it isn't on the frame it's at");
    zox_tst_check(zox_getv(still, FlowTurn) == 0, "it walks standing still");
    zox_tst_check(zox_get_link(world, idler, FlowLink) == idle, "a flow there's none of isn't the first");
    zox_tst_check(zox_getv(idler, FlowTurn) > 0, "one by the time waits for its player to move");
    play_flow(world, walker, "idle");
    zox_tst_check(zox_get_link(world, walker, FlowLink) == idle && zox_getv(walker, FlowTurn) == 0, "another flow isn't from its start");
    zox_delete(flow_play_group);
    for (int i = 0; i < 3; i++) {
        zox_delete(flow_play_players[i]);
    }
}
