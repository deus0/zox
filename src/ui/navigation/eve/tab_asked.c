// a tab asked for (TabAsked) is clicked by its player, and selected (the old tab's elements hide)
void navigation_tab_asked_event(iter* it) {
    zox_sys_world();
    const entity tab = zox_pair_second(world, it->event_id);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_unlink_all(world, e, TabAsked);
        if (zox_valid(tab)) {
            on_click_window_tab(world, (ClickEventData) { .clicker = zox_get_parent(world, e), .clicked = tab });
            raycaster_select_element(world, e, tab);
        }
    }
}
