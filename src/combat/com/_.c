zoxc_byte(CombatState);
zoxc_float(Damage);
zoxc_double(LastCombatTime);
zox_tag(AttackerLink);
zox_tag(AllyLink);   // -> who a character fights beside (a pal, its owner): neither harms the other (fun/allies.c)
zox_tag(JustHit);    // event tag, added when hit, removed by observer
zox_tag(Coward);    // runs from a battle, no foe to anyone
zox_tag(InBattle);  // a player's character a foe is fighting (in_battle_system)
zox_tag(BattleOver);        // event: its last foe is gone (in_battle_system), removed at the merge
zoxc_double(BattleTime);    // on a player's character, when a foe was last fighting it, on its clock

void zox_components_combat(ecs* world) {
    zoxd_byte(CombatState);
    zoxd_float(Damage);
    zoxd_double(LastCombatTime);
    zoxd_nf_link(AttackerLink);
    zoxd_nf_link(AllyLink);
    zoxd_tag(JustHit);
    zoxd_tag(Coward);
    zox_add(zox_id(Coward), Saved);     // its nature, a saved character's
    zoxd_tag(InBattle);
    zoxd_nf_tag(BattleOver);
    zoxd_double(BattleTime);
}
