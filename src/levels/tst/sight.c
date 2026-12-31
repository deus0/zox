// tst: level_sight, what senses see with no terrain (sense_line_clear): not through a solid box, over it and beside it they do
//  - run: bash bsh/tst.sh level_sight
static byte zox_tst_level_sight_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_level_sight_check(ecs* world) {
    const float3 a = { 0, 1, -2 }, b = { 0, 1, 2 };
    zox_tst_check(sense_line_clear(world, 0, a, b), "it doesn't see across nothing");
    const entity wall = spawn_solid_box(world, 0, (float3) { 0, 1, 0 }, (float3) { 2, 2, 0.2f }, quaternion_identity, color_white);
    zox_tst_check(!sense_line_clear(world, 0, a, b), "it sees through a wall");
    zox_tst_check(sense_line_clear(world, 0, (float3) { 0, 2.5f, -2 }, (float3) { 0, 2.5f, 2 }), "it doesn't see over a wall");
    zox_tst_check(sense_line_clear(world, 0, (float3) { 1.5f, 1, -2 }, (float3) { 1.5f, 1, 2 }), "it doesn't see past a wall's end");
    zox_delete(wall);
}
