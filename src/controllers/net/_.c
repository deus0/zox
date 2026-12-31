/*
 * +------------------------------------------------------------------+
 * | Zox Module: Controllers Net                                      |
 * |                                                                  |
 * |  Players' characters in a room - Their bodies on the others      |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *  Players' characters on networking's rooms:
 *
 *      - a player's room or net player streams its character (NetTransformLink)
 *      - a joined player's character spawns where the host's is (SpawnPosition), from a seed of its own (Seed)
 *      - each peer has a body (NetBody): a skeleton character from its seed, dressed as a player, following its
 *          streamed transform
 *      - a host keeps land round each of its peers (sys/land.c)
 *
 *  Off with zox_disable_net.
 */
#include "com/_.c"

entity prefab_net_body;

// a peer's body: a skeleton character, like a player's, that physics moves but doesn't pull down or collide (its
//  velocity follows its streamed position, net_body_follow_system), no controller, ai or saving
entity spawn_prefab_net_body(ecs* world) {
    zox_prefab_child(prefab_character3_skeleton);
    zox_prefab_name("net_body");
    zox_add(e, NetBody);
    zox_add(e, DisableGravity);
    // not stopped by this machine's terrain: it goes where its player is (their worlds can differ, a door, an edit). So nothing here
    //  tells it stands on the ground either, its player does (NetOnGround)
    zox_add(e, NoClip);
    return e;
}

void spawn_prefabs_controllers_net(ecs* world) {
    prefab_net_body = spawn_prefab_net_body(world);
}

#include "bodies.c"
#include "sys/_.c"
#include "eve/_.c"

#ifdef zox_tests
#include "tst/_.c"
#endif

void import_controllersnet(ecs* world) {
    zox_module(controllersnet);
    zox_components_controllers_net(world);
    spawn_prefabs_controllers_net(world);
    zox_systems_controllers_net(world);
    define_systems_controllersnet(world);
    zox_events_controllersnet(world);
#ifdef zox_tests
    zox_tsts_controllers_net();
#endif
}
