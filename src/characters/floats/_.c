// Floating: a character held in the air by its own beats, a jelly's bell (doc/modules/characters.md#floating)
//  - float_begin on its kind (or on one by itself) is all: how high over the ground
#include "com/_.c"
#include "set/_.c"
#include "fun/_.c"
#include "sys/_.c"

// a kind that floats, metres over the ground
void float_begin(ecs* world, entity e, float height) {
    zox_setv(e, FloatHeight, height);
    zox_add(e, HeightItself);       // a copy of it beats for itself
    zox_setv(e, FloatPulse, 0);
    zox_set(e, SurfaceProbe, { { .asks = 0 } });
}

void import_floats(ecs* world) {
    zox_module(floats);
    zox_components_floats(world);
    zox_systems_floats(world);
}
