#include "registers.c"
#include "load.c"

void zox_events_reload(ecs* world) {
    zox_on_add(library_load_event, [in] reload.LibraryPath, [none] core.Dirty);
}
