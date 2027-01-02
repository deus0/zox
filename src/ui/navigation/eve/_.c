#include "tab_asked.c"

void zox_events_navigation(ecs* world) {
    zox_on_add(navigation_tab_asked_event, [none] ui.Navigator, [none] (ui.TabAsked, *));
}
