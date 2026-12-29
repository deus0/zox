zoxc_float(FloatHeight);     // metres over the ground it floats at: a kind's, what makes a character one that floats
zoxc_float(FloatPulse);      // its bell's beats so far, their fraction how far through the one it's in: its force and its squeeze go by it

void zox_components_floats(ecs* world) {
    zoxd_float(FloatHeight);
    zoxd_float(FloatPulse);
}
