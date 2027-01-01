/*
 * +------------------------------------------------------------------+
 * | Zox Module: Builder                                              |
 * |                                                                  |
 * |  Walls - Rooms - Roofs - Stairs, By Node Graphs                  |
 * |                                                                  |
 * |  Uses: Nodes - Geometry - Rendering - Textures - Colliders       |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *  - a build is a graph (its first line "build <name>"): shapes, what's done to them, how they're drawn and where they're put
 *  - spawn_build(world, parent, name, position, rotation) makes one, once its file's read
 *  - doc/modules/builder.md
 */
#include "dat/_.c"
#include "com/_.c"
#include "fun/_.c"
#include "io/lines.c"
#include "ins/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_builder(ecs* world) {
    zox_module(builder);
    zox_components_builder(world);
    set_builder_nodes(world);
    spawn_builder_source(world, "cube", cube2_vertices, cube2_vertices_length, cube2_uvs, cube2_indicies, cube2_indicies_length);
    add_node_preview(spawn_builder_preview);
    zox_systems_builder(world);
#ifdef zox_tests
    zox_tsts_builder();
#endif
}
