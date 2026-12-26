// a pounce (fun/pounce.c, a melee SkillUsing): it squashes down, springs at what it aims at (RaycastAim, else ahead) stretched up, hits
//  the first character it touches in the air (pounce_touch), once, and is round again as it lands
//  - by its speed stat (character_speed): a slow one (a low level slime) squashes longer, a tell, and leaps slower
#define pounce_crouch 0.3           // seconds squashing down
#define pounce_air 0.7              // seconds in the air at most
#define pounce_leap 5.0f            // its speed at its target
#define pounce_jump 4.5f            // its speed up

void pounce_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SkillUsing);
    zox_sys_in(SkillUsedAt);
    zox_sys_in(Position3D);
    zox_sys_in(Rotation3D);
    zox_sys_in(Grounded);
    zox_sys_out(Scale3);
    zox_sys_in(Velocity3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SkillUsing, skill);
        zox_sys_i(SkillUsedAt, start);
        zox_sys_i(Position3D, position);
        zox_sys_i(Rotation3D, rotation);
        zox_sys_i(Grounded, grounded);
        zox_sys_o(Scale3, scale);
        zox_sys_i(Velocity3D, velocity);
        if (!zox_valid(skill->value) || !zox_has(skill->value, Melee)) {
            continue;
        }
        const float t = zox_current_time - start->value;
        const float speed = character_speed(world, e);
        const float crouch = pounce_crouch / speed;
        if (!zox_has(e, SkillReleased)) {
            // squashing down, wider
            const float s = float_min(t / crouch, 1);
            scale->value = (float3) { 1 + 0.3f * s, 1 - 0.4f * s, 1 + 0.3f * s };
            if (t < crouch) {
                continue;
            }
            float3 ahead = zox_has(e, RaycastAim) ?
                float3_sub(zox_getv(e, RaycastAim), position->value) :
                quaternion_to_normal(rotation->value);
            ahead.y = 0;
            ahead = float3_normalize(ahead);
            // a kick to the leap's velocity (what's left of its own after this frame's drag taken off)
            const float3 leap = { ahead.x * pounce_leap * speed, pounce_jump, ahead.z * pounce_leap * speed };
            physics3_kick(world, e, float3_sub(leap, float3_scale(velocity->value, physics3_body_step(world, e).keep)));
            zox_add(e, SkillReleased);
            zox_set(e, OverlapEvent, { pounce_touch });
            continue;
        }
        // in the air: stretched up, easing back round
        const float k = float_min((t - crouch) / pounce_air, 1);
        scale->value = (float3) { 1 - 0.15f * (1 - k), 1 + 0.3f * (1 - k), 1 - 0.15f * (1 - k) };
        // it listens (OverlapEvent) till it has hit
        const entity hit = zox_has(e, OverlapEvent) && !zox_has(e, Dead) ? zox_get_link(world, e, SkillHit) : 0;
        if (zox_valid(hit)) {
            const float damage = get_skill_damage(world, skill->value, e,
                zox_getv(skill->value, SkillDamage), zox_getv(skill->value, SkillDamageMax));
            skill_hit_character(world, skill->value, e, hit, damage, float3_normalize(float3_sub(zox_getv(hit, Position3D), position->value)));
            zox_remove(e, OverlapEvent);
        }
        if (k >= 1 || (grounded->value && t > crouch + 0.2f)) {
            skill_using_end(world, e);
            zox_remove(e, Scale3);
        }
    }
    zox_sys_on_end();
} zoxd_system(pounce_system);
