#include "due.c"

void zox_events_events(ecs* world) {
    zox_on_add(event_due_event, [in] events.TimedEvent, [in] events.EventInput, [none] events.EventDue);
}
