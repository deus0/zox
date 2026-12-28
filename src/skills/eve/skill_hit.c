// A skill in use hit someone (SkillHit, whatever found them: a pounce's touch, a tentacle's particles): it hurts them, once
//  - the one place a used skill's hit lands. What moves it and what finds who it hits only link them, on the workers
//  - who's hit is the link's target: no term gives where they are, so it's asked of them
void on_skill_hit(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SkillUsing);
    zox_sys_in(Position3D);
    const entity hit = zox_pair_second(world, it->event_id);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SkillUsing, skill);
        zox_sys_i(Position3D, position);
        if (zox_valid(skill->value) && zox_valid(hit) && !zox_has(e, Dead)) {
            skill_hit(world, skill->value, e, hit, float3_normalize(float3_sub(zox_getv(hit, Position3D), position->value)));
        }
    }
}
