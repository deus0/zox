#include "timed.c"

void zox_systems_events(ecs* world) {
    // main thread: it calls the function it is given through a pointer, and some create (delay_spawn_menu_realm)
    zox_system_1(
        timed_event_system,
        zoxp_spawn,
        [in] events.TimedEvent,
        [in] events.EventInput,
        [out] events.EventTime,
    );
}
