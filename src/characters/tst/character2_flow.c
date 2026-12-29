// tst: character2_flow, what a 2D character does is the flow it plays: moving its walk at its speed in its own widths, still its idle
//  - bare: a body's velocity and a group with the two flows
static entity character2_flow_group, character2_flow_walker;

static byte zox_tst_character2_flow_ready(ecs* world) {
    static byte phase;
    if (!phase) {
        character2_flow_group = zox_new();
        const entity frames[] = { zox_new(), zox_new() };
        spawn_flow(world, character2_flow_group, "idle", 1, 0, frames, 1);
        spawn_flow(world, character2_flow_group, "walk", 0, 1, frames + 1, 1);
        const entity e = zox_new();
        zox_setv(e, Velocity2D, ((float2) { -2, 0 }));
        zox_setv(e, Scale1, 0.5f);
        zox_setv(e, Character2Doing, 255);
        add_flow_player(world, e, character2_flow_group);
        character2_flow_walker = e;
        phase = 1;
        return 0;
    }
    const entity flow = zox_get_link(world, character2_flow_walker, FlowLink);
    zox_tst_waiting = phase == 1 ? "it to walk" : "it to stand";
    if (!flow || flow != find_flow(world, character2_flow_group, phase == 1 ? "walk" : "idle")) {
        return 0;
    }
    if (phase == 1) {
        zox_tst_check(zox_getv(character2_flow_walker, FlowSpeed) == 4, "it walks [%.2f] of its widths a second", zox_getv(character2_flow_walker, FlowSpeed));
        zox_setv(character2_flow_walker, Velocity2D, float2_zero);
        phase = 2;
        return 0;
    }
    zox_delete(character2_flow_walker);
    zox_delete(character2_flow_group);
    return 1;
}
