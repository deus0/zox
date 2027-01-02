#include "timed.c"

void zox_systems_events(ecs* world) {
    // at the frame's end: one of no time (0) waits for what the frame it was asked in places and lays out
    zox_system(
        timed_event_system,
        zoxp_cleanup,
        [out] events.EventTime,
        [none] events.TimedEvent,
        [none] !events.EventDue
    );
}
