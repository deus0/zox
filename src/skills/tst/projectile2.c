// tst: projectile2, a 2D character's shoot skill, the one system 3D's use, shoots from its middle on its plane
//  - at who it's after (Target), else the way its picture points
//  - the first body on the shot's move is hit and no other, by its damage, however fast it goes, and the shot is gone
//  - who shot it isn't hit, nor one out of health
//  - run: bash bsh/tst.sh projectile2 --module skills
static byte zox_tst_projectile2_ready(ecs* world) {
    zox_tst_waiting = "the 2D character and projectile prefabs";
    return zox_valid(prefab_character2) && zox_valid(prefab_projectile2);
}

static entity zox_tst_projectile2_body(ecs* world, entity terrain, float2 position) {
    const entity e = zox_ins(world, prefab_character2);
    zox_setv(e, Scale1, 1);
    set_tile_body(world, e, terrain, position, float2_single(0.5f));
    const entity health = zox_new();
    zox_add(health, StatHealth);
    zox_setv(health, StatValue, 10);
    zox_setv(health, StatValueMax, 10);
    zox_set_parent(world, health, e);
    return e;
}

static float zox_tst_projectile2_health(ecs* world, entity e) {
    return zox_getv(zox_get_child_by_id(world, e, zox_id(StatHealth)), StatValue);
}

// a skill used once: the shot it made
static entity zox_tst_projectile2_shoot(ecs* world, entity skill, entity user) {
    zox_setv(skill, Activate, zox_dirty_active);
    zox_run(world, zox_id(shoot_system));
    zox_setv(skill, Activate, 0);
    entity shot = 0;
    zox_each_linked(world, ProjectileUser, user, e) {
        shot = e;
    }
    return shot;
}

static void zox_tst_projectile2_check(ecs* world) {
    const double dt = zox_delta_time;
    zox_delta_time = 1.0 / 60;
    const entity realm = zox_new(), terrain = spawn_chunk2_parent(world, realm);
    zox_setv(terrain, Scale1, 0.5f);
    spawn_chunk2(world, terrain, int2_zero, NULL);
    const entity user = zox_tst_projectile2_body(world, terrain, (float2) { 2, 2 });
    const entity close = zox_tst_projectile2_body(world, terrain, (float2) { 5, 2 }), further = zox_tst_projectile2_body(world, terrain, (float2) { 7, 2 });
    zox_run(world, zox_id(chunk2_link_system));
    const entity skill = zox_ins(world, prefab_skill_shoot);
    zox_set_parent(world, skill, user);
    zox_setv(skill, SkillRange, 4);
    zox_setv(skill, SkillDamage, 4);
    zox_setv(skill, SkillDamageMax, 4);
    entity shot = zox_tst_projectile2_shoot(world, skill, user);
    zox_tst_check(shot && zox_getv(shot, Velocity2D).y > 0 && fabsf(zox_getv(shot, Velocity2D).x) < 0.01f, "after nobody it isn't shot the way it points");
    zox_delete(shot);
    zox_setv(user, Target, further);
    shot = zox_tst_projectile2_shoot(world, skill, user);
    zox_tst_check(shot && zox_getv(shot, Velocity2D).x > 0 && fabsf(zox_getv(shot, Velocity2D).y) < 0.01f, "it isn't shot at who it's after");
    if (shot) {
        zox_run(world, zox_id(projectile2_hit_system));
        zox_tst_check(zox_alive(shot) && zox_tst_projectile2_health(world, user) == 10, "it hit who shot it");
        zox_setv(shot, Velocity2D, ((float2) { 1000, 0 }));     // past both in a frame
        zox_run(world, zox_id(projectile2_hit_system));
        zox_tst_check(!zox_alive(shot), "the shot goes on after its hit");
    }
    const float left = zox_tst_projectile2_health(world, close);
    zox_tst_check(left < 10 && zox_tst_projectile2_health(world, further) == 10, "the first on its way has [%f] health left, the one behind [%f]",
        left, zox_tst_projectile2_health(world, further));
    zox_tst_check(zox_getv(close, Acceleration2D).x > 0, "the hit didn't kick it");
    zox_setv(zox_get_child_by_id(world, close, zox_id(StatHealth)), StatValue, 0);
    shot = zox_tst_projectile2_shoot(world, skill, user);
    if (shot) {
        zox_setv(shot, Velocity2D, ((float2) { 1000, 0 }));
        zox_run(world, zox_id(projectile2_hit_system));
    }
    zox_tst_check(zox_tst_projectile2_health(world, further) < 10, "one out of health stopped a shot");
    zox_delete(user);
    zox_delete(close);
    zox_delete(further);
    zox_delete(realm);
    zox_delta_time = dt;
}
