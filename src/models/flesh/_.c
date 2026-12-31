// A submodule of models: flesh nodes, a body grown round bones (doc/modules/models.md#flesh). They run by the models graph runner, on limbs' pieces
#include "fun/skeleton.c"
#include "fun/mass.c"
#include "fun/pad.c"
#include "fun/strand.c"
#include "fun/stroke.c"
#include "fun/group.c"
#include "fun/crease.c"
#include "fun/part.c"
#include "fun/skin.c"
#include "fun/hair.c"
#include "sys/run.c"
#include "sys/cut.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_flesh_models(ecs* world) {
    zox_module(flesh_models);
    zox_components_flesh(world);
}
