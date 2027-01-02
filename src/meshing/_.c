#include "meshing2/_.c"
#include "meshing3/_.c"
#include "marching3/_.c"

void import_meshing(ecs* world) {
    zox_module(meshing);
    zox_add_module(meshing2);
    zox_add_module(meshing3);
    zox_add_module(marching3);
}
