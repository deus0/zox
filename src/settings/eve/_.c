#include "arg.c"

void zox_events_settings(ecs* world) {
    zox_on_add(set_setting_arg_event, [none] args.ArgInvoke);
}
