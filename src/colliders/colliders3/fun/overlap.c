// a body that listens (OverlapEvent) hears it touches another: told by whoever finds touches (sys/spheres.c, physics3/loose3)
void overlap_tell(ecs* world, entity e, entity other) {
    const OverlapEvent* event = zox_get(e, OverlapEvent);
    if (event && event->value) {
        (*event->value)(world, e, other);
    }
}
