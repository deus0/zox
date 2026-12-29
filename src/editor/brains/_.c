// Brains: a running brain in the node graph window (ins/nodegraph), a neuron a node and a link a wire (doc/modules/editor.md#brains)
//  - the window is node graphs' own: this is what it asks of a brain, how its nodes and wires look, and what's live on them
//  - an edit is a line of the brain's text (neurals' brain_ask), so the window does nothing a file can't
// its components: ../com/_.c, node graphs' clicks ask for one
#include "fun/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "eve/_.c"
#include "dbg/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_brains(ecs* world) {
    zox_module(brains);
    zox_components_brains(world);
    zox_systems_brains(world);
    zox_events_brains(world);
    zox_debug_brains(world);
#ifdef zox_tests
    zox_tsts_brains();
#endif
}
