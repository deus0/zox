zox_tag(AutoActions);       // a character that uses its skills by itself (sys/auto.c)
zox_tag(SkillSummons);      // a skill that keeps bodies out, SkillCount of them
zoxc_float(SkillTether);    // tiles, one further off its user is let go and another comes
zoxc_float(SkillRaises);    // seconds, how long who its user kills is up again on its side, SkillCount of them at once
zox_tag(Summoned2);         // a body one keeps
zox_tag(SummonedBy);        // -> its skill

static void zox_components_skills2(ecs* world) {
    zoxd_tag(AutoActions);
    zoxd_tag(SkillSummons);
    zoxd_float(SkillTether);
    zoxd_float(SkillRaises);
    zoxd_tag(Summoned2);
    zoxd_nf_link(SummonedBy);
}
