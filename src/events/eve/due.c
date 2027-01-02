// a call whose time is up (EventDue) is made, once, and its entity goes
void event_due_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TimedEvent);
    zox_sys_in(EventInput);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TimedEvent, event);
        zox_sys_i(EventInput, input);
        if (event->value && zox_has(e, EventInput2)) {
            ((void (*)(ecs*, entity, entity)) event->value)(world, input->value, zox_getv(e, EventInput2));
        } else if (event->value) {
            ((void (*)(ecs*, entity)) event->value)(world, input->value);
        }
        zox_delete(e);
    }
}
