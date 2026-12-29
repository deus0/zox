/*
 * +------------------------------------------------------+
 * | Zox Module: Logs Net                                 |
 * |                                                      |
 * |  Chat - A line typed - Said to a room - In the log   |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *  - ActionChat opens a field on the player's canvas (ins, fun/field.c), Enter says it, Escape or B closes it
 *  - what's said goes to the room's host, which sends it on to the others (fun/say.c), and is a line of each one's log
 *
 *  Off with zox_disable_net.
 */
#define chat_text_max 100                   // a line's letters: they still read at this many across the line to type in
#define chat_columns 36                     // a longer line goes on in the next, as wide as the log's window shows
#define chat_seconds 1.0                    // a player says one this often
#define chat_burst 4.0                      // and this many seconds' worth at once, after being quiet
#define chat_name_max 24

#include "com/_.c"
#include "ins/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_logsnet(ecs* world) {
    zox_module(logsnet);
    zox_components_logsnet(world);
    zox_setv(zox_id(GameLogChat), NetSaidType, zox_net_register_packet("chat", 0));
    zox_setv(prefab_net_peer, ChatTime, 0);
    zox_setv(prefab_player, ChatTime, 0);
    spawn_actions_chat(world);
    zox_systems_logsnet(world);
    zox_events_logsnet(world);
#ifdef zox_tests
    zox_tsts_chat();
#endif
}
