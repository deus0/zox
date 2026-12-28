// links: one entity points at another, and is told when the other is deleted
//  bash bsh/build.sh links --logs --run

// a link is a tag naming the pointing, declared once. A link is an entity id, not an owner: deleting
// the follower leaves the leader alone
zox_tag(LeaderLink);        // follower -> its leader

// runs the frame after the leader is deleted, with the follower and the target that went. The link is already cleared
void on_leader_gone(ecs* world, entity e, entity target) {
    zox_log("[%s] lost its leader, it follows [%s] now", zox_get_name(e),
        zox_valid(zox_get_link(world, e, LeaderLink)) ? "somebody" : "nobody");
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "links";
    zoxd_nf_link(LeaderLink);       // one target: linking again replaces it
    zox_on_unlink(on_leader_gone, LeaderLink);
    const entity leader = zox_new();
    zox_set_name(leader, "leader");
    zox_setv(leader, DestroyInTime, 2.0f);      // seconds to live: it's deleted after
    const entity follower = zox_new();
    zox_set_name(follower, "follower");
    zox_set_link(world, follower, LeaderLink, leader);
    zox_log("[%s] follows [%s]", zox_get_name(follower), zox_get_name(zox_get_link(world, follower, LeaderLink)));
}

// It logs, and two seconds later the leader is deleted:
//  [follower] follows [leader]
//  [follower] lost its leader, it follows [nobody] now
