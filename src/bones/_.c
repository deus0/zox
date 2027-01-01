/*
 * +------------------------------------------------------+
 * | Zox Module: Bones                                    |
 * |                                                      |
 * |  Skeletons - Joints - Poses - Animation - Hierarchy  |
 * |  ik: arms reaching for a point (ik/_.c)              |
 * |  handling: holding, dragging, pushing (handling/)    |
 * |  muscles: what turns a body's bones (muscles/)       |
 * |                                                      |
 * +------------------------------------------------------+
 */
#include "shd/_.c"
#include "dat/_.c"
#include "com/_.c"
#include "ik/com/_.c"
#include "handling/com/_.c"
#include "muscles/com/_.c"
#include "muscles/fun/pose.c"      // every pose writer asks by it
#include "set/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "ins/body_bones.c"
#include "ins/body_model.c"
#include "sys/_.c"
#include "fun/_.c"
#include "ins/capsule_body.c"
#include "ins/solid_box.c"
#include "eve/_.c"
#include "ik/_.c"
#include "handling/_.c"
#include "muscles/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_bones(ecs* world) {
    zox_module(bones);
    zox_components_bones(world);
    zox_systems_bones(world);
    zox_add_module(ik);
    zox_add_module(handling);
    zox_add_module(muscles);
    spawn_prefabs_bones(world);
    spawn_launch_arg(world, zox_lookup(world, "bones"), "--bones");
    zox_events_bones(world);
#ifdef zox_tests
    zox_tsts_bones(world);
#endif
}