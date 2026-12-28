// Viewers: windows of the editor's that show one thing through a camera of their own (doc/modules/editor.md)
//  - the scene: the world, flown through
//  - a texture, a model, a mesh or a sound, opened from the inspector (eve/open.c)
#include "com/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "dbg/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_viewers(ecs* world) {
    zox_module(viewers);
    zox_components_viewers(world);
    spawn_actions_viewers(world);
    zox_systems_viewers(world);
    zox_events_viewers(world);
#ifdef zox_tests
    zox_tsts_viewers();
#endif
}
