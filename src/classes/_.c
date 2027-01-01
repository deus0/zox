/*
 * +------------------------------------------------------------------+
 * | Zox Module: Classes                                              |
 * |                                                                  |
 * |  Roles - Archetypes - Progression - Abilities - Class State      |
 * |                                                                  |
 * +------------------------------------------------------------------+
 */
#include "com/_.c"

void import_classes(ecs* world) {
    zox_module(classes);
    zox_components_classes(world);
}
