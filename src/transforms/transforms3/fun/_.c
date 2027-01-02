// a 3D ui element, left out of the 2D hierarchy (transforms2/sys/children.c)
byte transform2_is3D(ecs* world, entity e) {
    return zox_has(e, LocalPosition3D);
}
