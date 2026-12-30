// Spawns a projectile from raycast point, drawn as its skill's model (ModelLink) or a cube without one
#define shoot_speed 4.0f       // a shot's speed a unit of its skill's range, a second
#define shoot_size 0.1f        // a shot's size, metres, without its skill's own (Scale1)
#define shoot_speed2 2.0f      // a 2D one's speed, and how much further than its range it goes
#define shoot_reach2 1.25f

// a 2D user's: from its shoot point along its plane
static entity shoot2(ecs* world, entity skill, entity user, float range, float damage, color tint) {
    float2 from, way;
    user_shoot_point2(world, user, &from, &way);
    const float speed = shoot_speed2 * range;
    return spawn_projectile2(world, user, skill, from, (float2) { way.x * speed, way.y * speed },
        zox_has(skill, Scale1) ? zox_getv(skill, Scale1) : shoot_size, shoot_reach2 / shoot_speed2, damage, tint);
}

void shoot_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Activate);
    zox_sys_in(SkillRange);
    zox_sys_in(SkillDamage);
    zox_sys_in(SkillDamageMax);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e()
        zox_sys_i(Activate, active);
        zox_sys_i(SkillRange, range);
        zox_sys_i(SkillDamage, damage_min);
        zox_sys_i(SkillDamageMax, damage_max);
        if (active->value != zox_dirty_active) {
            continue;
        }
        // user validation
        entity user = zox_get_parent(world, e);
        // entity user = userLink->value;
        if (!zox_valid(user)) {
            zox_loge("Skill has Invalid User [%s]",
                zox_get_name(e));
            continue;
        }
        if (zox_has(user, Dead)) {
            if (dbg_log) {
                zox_logw("User [%s] is Dead, Cannot Attack.",
                    zox_get_name(user));
            }
            continue;
        }
        if (!skill_pay_cost(world, e, user)) {
            continue;
        }
        // projectile takes the skills color
        const color projectile_color = zox_has(e, Color) ? zox_getv(e, Color) : color_white;
        const float damage = get_skill_damage(world, e, user, damage_min->value, damage_max->value);
        if (zox_has(user, Position2)) {
            const entity shot = shoot2(world, e, user, range->value, damage, projectile_color);
            if (zox_has(e, Brightness)) {
                zox_setv(shot, Brightness, zox_getv(e, Brightness));
            }
            continue;
        }
        float3 position;
        float4 rotation;
        user_shoot_point(world, user, &position, &rotation);
        const float shot_speed = shoot_speed * range->value;
        // one aiming (an npc at its threat, RaycastAim) shoots at where its attacker will be, compensating for the
        // projectile's gravity over that flight
        if (zox_has(user, RaycastAim)) {
            float3 aim = zox_getv(user, RaycastAim);
            const entity attacker = zox_get_link(world, user, AttackerLink);
            if (zox_valid(attacker) && zox_has(attacker, Velocity3D)) {
                const float flight = float3_length(float3_sub(aim, position)) / shot_speed;
                float3 velocity = zox_getv(attacker, Velocity3D);
                velocity.y = 0;
                aim = float3_add(aim, float3_scale(velocity, flight));
            }
            float3 to_aim = float3_sub(aim, position);
            const float flight = float3_length(to_aim) / shot_speed;
            const float3 gravity = zox_getv(prefab_projectile, Gravity3D);
            to_aim = float3_sub(to_aim, float3_scale(gravity, 0.5f * flight * flight));
            rotation = quaternion_from_between_vectors((float3) { 0, 0, -1 }, float3_normalize(to_aim));
        }
        const entity model = zox_get_link(world, e, ModelLink);
        if (zox_valid(model)) {
            spawn_projectile_model(world, model, user, e, position, rotation, shot_speed, damage, projectile_color);
            continue;
        }
        const entity shot = spawn_projectile(
            world,
            prefab_projectile,
            user,
            e,
            position,
            rotation,
            zox_has(e, Scale1) ? zox_getv(e, Scale1) : shoot_size,
            shot_speed,
            damage,
            projectile_color);
        // and its glow: past 1 it blooms
        if (zox_has(e, Brightness)) {
            zox_setv(shot, Brightness, zox_getv(e, Brightness));
        }
    }
    zox_sys_on_end();
} zoxd_system(shoot_system);
