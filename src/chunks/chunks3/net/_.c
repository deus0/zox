/*
 * +------------------------------------------------------------------+
 * | Zox Module: Chunks3 Net                                          |
 * |                                                                  |
 * |  Block edits shared through a room                               |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *  A terrain's edits (chunks3/edits) on networking's rooms, said by the journal (net_say) as the bytes their file has:
 *
 *      - the host decides: a client's own is in its terrain at once, and asked of the host. The host says it to everyone, who made
 *          it too. So two edits of one block end as the host's
 *      - one the host never said is asked again of the next host (networking/fun/takeover.c)
 *      - a client asks for them once it has a terrain. It's told all there are, those nearest it first and some a frame, and each new one
 *      - what followed from an edit by a rule isn't said by a client: the host's rules did it too
 *
 *  Off with zox_disable_net.
 */
#include "com/_.c"
#include "fun/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_chunks3net(ecs* world) {
    zox_module(chunks3net);
    zox_components_chunks3net(world);
    zox_setv(zox_id(EditsAsked), NetSaidType, zox_net_register_packet("edits", 0));
#ifdef zox_tests
    zox_tsts_chunks3net();
#endif
}
