/*
 * +------------------------------------------------------+
 * | Zox Module: Muscles (bones submodule)                |
 * |                                                      |
 * |  What a body's bones are asked to be, and what they  |
 * |  become by its muscles, their weight and the ground  |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *  - whoever poses a bone (the walk, ik, a swing, the head's look) says its wanted turn (bone_pose_set, fun/pose.c) and
 *    writes nothing else. A far body has no muscles: its wanted turn is its turn
 *  - a near body's muscles turn it there (fun/muscle.c), as strong as its limb is heavy and long (fun/weigh.c), so a
 *    body of any build moves alike with nothing set by hand
 *  - what a limb touches stops it (fun/touch.c), by the contacts its terrain found for it (terrains collisions)
 *  - limp, it's the same with no muscles: its weight turns it, its joints and the ground hold it
 */
// its components are included with the bones' (bones/_.c), as the poses are asked for by all of them
#include "fun/_.c"
#include "sys/_.c"

void import_muscles(ecs* world) {
    zox_module(muscles);
    zox_components_muscles(world);
    zox_systems_muscles(world);
}
