// tst: character2_flow, what a 2D character does is the flow it plays: moving its walk at its speed in its own widths, still its idle
//  - with gravity: off the ground its air, its turn by how fast it rises or falls. Down a step it still walks
//  - round to the other side and down from the air it plays those once, then goes on; a group without them goes straight on
//  - bare: a body's velocity and a group with the flows
static void zox_tst_character2_flow_check(ecs* world) {
    const entity group = zox_new(), e = zox_new();
    const char* const names[] = { "idle", "walk", "air", "turn", "land" };
    for (int i = 0; i < 5; i++) {
        const entity frame = zox_new(), flow = spawn_flow(world, group, names[i], 0, i == 1, &frame, 1);
        if (i > 2) {
            zox_add(flow, FlowOnce);
        }
    }
    zox_setv(e, Velocity2D, float2_zero);
    zox_setv(e, Scale1, 0.5f);
    zox_setv(e, Grounded, 1);
    zox_setv(e, Gravity2D, ((float2) { 0, -10 }));
    zox_setv(e, Character2Doing, 255);
    zox_setv(e, PictureFlip, 0);
    zox_setv(e, FlipX, 0);
    add_flow_player(world, e, group);
    // a leap starts at 4 (its height's 1.6 widths), a step's fall ends at 3
    const struct { const char* what; float2 velocity; byte grounded; const char* flow; float turn; byte flip, played; } cases[] = {
        { "it stands", { 0, 0 }, 1, "idle", 0 }, { "it walks", { -2, 0 }, 1, "walk", 0 }, { "down a step", { -2, -2 }, 0, "walk", 0 },
        { "it leaps", { -2, 4 }, 0, "air", 0 }, { "past the top", { -2, -0.04f }, 0, "air", 0.505f }, { "it falls", { 0, -3.2f }, 0, "air", 0.9f },
        { "it lands", { 0, 0 }, 1, "land", 0 },
        { "low yet", { -2, 0 }, 1, "land", 0 }, { "up again", { -2, 0 }, 1, "walk", 0, 0, 1 }, { "it turns round", { -2, 0 }, 1, "turn", 0, 1 },
        { "round", { 0, 0 }, 1, "idle", 0, 1, 1 }, { "off an edge", { 0, -3.2f }, 0, "air", 0.9f, 1 }, { "round in the air", { 0, -3.2f }, 0, "air", 0.9f, 0 },
        { "down, the same way", { 0, 0 }, 1, "land", 0, 0 } };
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); i++) {
        zox_setv(e, Velocity2D, cases[i].velocity);
        zox_setv(e, Grounded, cases[i].grounded);
        zox_setv(e, FlipX, cases[i].flip);
        if (cases[i].played) {
            zox_setv(e, FlowTurn, 1);     // as flow_step_system leaves it
        }
        zox_run(world, zox_id(character2_flow_system));
        const entity flow = zox_get_link(world, e, FlowLink);
        const char* plays = flow ? zox_get(flow, ZoxName)->value : "none";
        zox_tst_check(!strcmp(plays, cases[i].flow), "%s: it plays [%s]", cases[i].what, plays);
        zox_tst_check(zox_getv(e, PictureFlip) == cases[i].flip, "%s: its picture is the other way round", cases[i].what);
        const float turn = zox_getv(e, FlowTurn);
        zox_tst_check(float_abs(turn - cases[i].turn) < 0.01f, "%s: it's at [%f] of its turn, not [%f]", cases[i].what, turn, cases[i].turn);
    }
    zox_setv(e, Velocity2D, ((float2) { -2, 0 }));
    zox_setv(e, FlowTurn, 1);
    zox_run(world, zox_id(character2_flow_system));
    zox_tst_check(zox_getv(e, FlowSpeed) == 4, "it goes [%.2f] of its widths a second", zox_getv(e, FlowSpeed));
    zox_delete(e);
    zox_delete(group);
}

static byte zox_tst_character2_flow_ready(ecs* world) {
    (void) world;
    return 1;
}
