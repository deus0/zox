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
// how one on its way goes round what is in it (sys/round.c): off the straight way to where it heads, 0 of all is straight on
typedef struct {
    float turn;         // radians, right is more
    float slowed;       // of its walk, 1 it waits
    float waited;       // seconds, for someone in its way
} WayRound;
zoxc_custom(WayRound);
// on one that a brain steers along its way (sys/steer.c, spawn_steer_brain)
zox_tag(SteerBrain);        // from it to its brain
typedef struct {
    float3 way;         // it goes, level
    float3 point;       // it goes to
    float left, nearest;    // metres to there, now and at best
    float stuck;        // seconds it got no nearer
    float faced;            // how much of its way was to there, 1 all, -1 away
    float patience;         // seconds stuck, then npc_move_system has it till its next point
} WaySteered;
zoxc_custom(WaySteered);
#define steer_senses 8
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
    zoxd(WayRound);
    zoxd_nf_link(SteerBrain);
    zoxd(WaySteered);
    zoxd_int3(DoorOpened);
    zoxd_nf_link(FollowTarget);
    zoxd_nf_link(RouteNext);
}
