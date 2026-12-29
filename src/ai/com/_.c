zox_tag(Npc);
zox_tag(Jumper);
zox_tag(Wanderer);
zoxc_byte(Behaviour);
zoxc_byte(DefaultBehaviour);
zoxc_float(Stroll);        // how much of its walk it goes at in no hurry, less than 1: a stroll (a kind's, the menu's walker). None: all of it
zoxc_float(MoveToBuffer);
zoxc_float3(TargetPosition);
zoxc_double(AttackAt);           // its next swing not before, backing off from its threat till near it
zox_tag(FollowTarget);     // npc -> the entity it follows
zox_tag(Stays);            // it stays where it is while nothing's up: at home for the night (npcs/sys/homes.c)
zoxc_int3(DoorOpened);     // the base of the door it opened on its way, to shut behind it (sys/doors.c)
zox_tag(RouteNext);        // waypoint -> the next: an npc following one goes on to it (sys/route.c)

// its settings, each its own tag (a setting's observer finds it by it, not its name)
zox_tag(SettingNoHumans);

void zox_components_npcs(ecs* world) {
    zoxd_tag(SettingNoHumans);

    zoxd_tag(Npc);
    zoxd_tag(Jumper);
    zoxd_tag(Wanderer);
    zoxd_byte(Behaviour);
    zoxd_byte(DefaultBehaviour);
    zoxd_float(Stroll);
    zoxd_float(MoveToBuffer);
    zoxd_float3(TargetPosition);
    zoxd_double(AttackAt);
    zoxd_tag(Stays);
    zoxd_int3(DoorOpened);
    zoxd_nf_link(FollowTarget);
    zoxd_nf_link(RouteNext);
}
