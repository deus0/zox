// tst: melee2, a 2D character's melee skill, the one system 3D's use, hurts all before it at once
//  - within its range (to their sides) and its arc of the way its picture's top points: not one behind, beside or past it
//  - not its user
//  - run: bash bsh/tst.sh melee2 --module skills
static void zox_tst_melee2_check(ecs* world) {
    const entity realm = zox_new(), terrain = spawn_chunk2_parent(world, realm);
    zox_setv(terrain, Scale1, 0.5f);
    spawn_chunk2(world, terrain, int2_zero, NULL);
    const float2 at = { 4, 4 };
    // before it, before it to a side, past its range, beside it, behind it, and one it stands on, just behind its middle
    const float2 places[] = { { 4, 5.5f }, { 4.8f, 5.2f }, { 4, 7 }, { 5.5f, 4 }, { 4, 2.5f }, { 4, 3.8f } };
    const byte hit[] = { 1, 1, 0, 0, 0, 1 };
    const entity user = zox_tst_projectile2_body(world, terrain, at);
    entity bodies[6];
    for (int i = 0; i < 6; i++) {
        bodies[i] = zox_tst_projectile2_body(world, terrain, places[i]);
    }
    zox_run(world, zox_id(chunk2_link_system));
    const entity skill = zox_ins(world, prefab_skill_melee);
    zox_set_parent(world, skill, user);
    zox_setv(skill, SkillRange, 1.5f);
    zox_setv(skill, SkillArc, 100 * degrees_to_radians);
    zox_setv(skill, SkillDamage, 4);
    zox_setv(skill, SkillDamageMax, 4);
    zox_setv(skill, Activate, zox_dirty_active);
    zox_run(world, zox_id(melee_system));
    for (int i = 0; i < 6; i++) {
        const float left = zox_tst_projectile2_health(world, bodies[i]);
        zox_tst_check((left < 10) == hit[i], "the one at [%.1fx%.1f] has [%f] health left", places[i].x, places[i].y, left);
        zox_delete(bodies[i]);
    }
    zox_tst_check(zox_tst_projectile2_health(world, user) == 10, "it hit itself");
    zox_delete(user);
    zox_delete(realm);
}
