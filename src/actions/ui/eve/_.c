void zox_events_actions_ui(ecs* world) {
    zox_on_add(
        on_action_swapped,
        [none] actions_ui.ActionSwapped,
    );
}
