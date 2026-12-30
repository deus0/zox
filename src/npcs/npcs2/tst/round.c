// tst: npc2_goes_round, two npc2s with a wall between them and who they go for go round it, one by each side, and get there
//  - run: bash bsh/tst.sh npc2_goes_round --module npcs
static byte zox_tst_round_at(lint seed, int2 tile) {
    (void) seed;
    return tile.x == 0 && tile.y >= -3 && tile.y <= 3;
}

static void zox_tst_npc2_round_check(ecs* world) {
    const double dt = zox_delta_time;
    zox_delta_time = 1.0 / 60;
    const entity realm = zox_new();
    spawn_block2(world, realm, 1, 1, "rock", color_white, 0);
    const entity terrain = spawn_chunk2_parent(world, realm);
    zox_setv(terrain, Scale1, 0.5f);
    spawn_chunks2(world, terrain, int2_single(-1), int2_zero, 0, zox_tst_round_at);
    const entity prey = zox_ins(world, prefab_character2);
    zox_setv(prey, Position2, ((float2) { 3, 0.1f }));
    entity bodies[2] = { 0 }, npcs[2] = { 0 };
    for (int i = 0; !bodies[0] || !bodies[1]; i++) {        // their ids say their side
        const entity e = zox_ins(world, prefab_character2);
        if (bodies[e & 1]) {
            continue;
        }
        bodies[e & 1] = e;
        zox_setv(e, Scale1, 0.5f);
        zox_setv(e, CharacterSpeed, 0.5f);
        set_tile_body(world, e, terrain, (float2) { -2, 0.1f }, float2_single(0.4f));
        npcs[e & 1] = spawn_npc2(world, e, 0.5f);
        zox_setv(npcs[e & 1], Target, prey);
        zox_setv(npcs[e & 1], ClockTime, npc2_wakes);
    }
    float2 sides = { 0, 0 };
    for (int step = 0; step < 60 * 8; step++) {
        zox_run(world, zox_id(npc2_chase_system));
        zox_run(world, zox_id(character2_move_system));
        zox_run(world, zox_id(friction2d_system));
        zox_run(world, zox_id(acceleration2d_system));
        zox_run(world, zox_id(tile_collision_system));
        sides.x = float_max(sides.x, zox_getv(bodies[0], Position2).y * zox_getv(bodies[1], Position2).y);
        sides.y = float_min(sides.y, zox_getv(bodies[0], Position2).y * zox_getv(bodies[1], Position2).y);
    }
    for (int i = 0; i < 2; i++) {
        const float2 at = zox_getv(bodies[i], Position2);
        zox_tst_check(float2_distance(at, zox_getv(prey, Position2)) < 0.7f, "one ended at [%f %f]", at.x, at.y);
        zox_delete(bodies[i]);
    }
    zox_tst_check(sides.y < -1, "they went the same side round");
    zox_delete(prey);
    zox_delete(realm);
    zox_delta_time = dt;
}
