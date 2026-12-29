/*
 * +------------------------------------------------------+
 * | Zox Module: Sharing Net                              |
 * |                                                      |
 * |  What's shared goes by each connection's journal     |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *  Off with zox_disable_net.
 */
#include "sys/_.c"
#include "eve/_.c"

void import_sharingnet(ecs* world) {
    zox_module(sharingnet);
    zox_systems_sharingnet(world);
    zox_events_sharingnet(world);
}
