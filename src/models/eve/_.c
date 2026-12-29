// model nodes' steps, run by their graph's stack (sys/stack.c)
#include "mutate.c"
#include "traces.c"
#include "leds.c"
#include "rune.c"
#include "shape.c"
#include "snapshot.c"
#include "graph_file.c"

void zox_events_models(ecs* world) {
    zox_on_add(graph_file_initialize_event, [in] saves.FolderPath, [none] models.GraphFile, [none] core.Initialize);
}
