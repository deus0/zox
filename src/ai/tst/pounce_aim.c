// tst: npc_pounce_aim, an npc in the air of its pounce goes on at its threat, it doesn't back off yet (attack_system)
//  - bare, its next swing far off: leaping (SkillUsing) it goes to its threat, landed it backs off to a side
//  - it steered back as it leapt and flew past whoever it leapt at (tst slime_pounce)
//  - run: bash bsh/tst.sh npc_pounce_aim
static void zox_tst_pounce_aim_check(ecs* world) {
    const entity e = zox_new(), threat = zox_new(), skill = zox_new();
    const float3 at = { 1, 0, 0 };
    zox_setv(threat, Position3D, at);
    zox_add(e, Npc);
    zox_setv(e, Behaviour, zox_behaviour_attack);
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, TargetPosition, float3_zero);
    zox_setv(e, MoveToBuffer, 0);
    zox_setv(e, ActiveAction, skill);
    zox_setv(e, ClockTime, 10);
    zox_setv(e, AttackAt, 12);
    zox_link(world, e, AttackerLink, threat);
    zox_setv(e, SkillUsing, skill);
    zox_run(world, zox_id(attack_system));
    float3 to = zox_getv(e, TargetPosition);
    zox_tst_check(float3_equals(to, at), "leaping it goes to [%.2f %.2f %.2f], not its threat", to.x, to.y, to.z);
    zox_remove(e, SkillUsing);
    zox_run(world, zox_id(attack_system));
    to = zox_getv(e, TargetPosition);
    zox_tst_check(to.x < 0, "landed it doesn't back off, it goes to [%.2f %.2f %.2f]", to.x, to.y, to.z);
}
