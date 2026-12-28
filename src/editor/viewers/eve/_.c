#include "open.c"

static entity viewer_picture_player(ecs* world, entity picture) {
    const entity canvas = zox_get_parent_by_id(world, picture, zox_id(Canvas));
    return zox_valid(canvas) ? zox_get_link(world, canvas, PlayerLink) : 0;
}

static void viewer_pointed_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity player = viewer_picture_player(world, it->entities[i]);
        if (zox_valid(player) && !viewer_map_on(world, player, zox_id(MapViewerHeld))) {
            viewer_point(world, player, it->entities[i]);
        }
    }
}

static void viewer_unpointed_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity player = viewer_picture_player(world, it->entities[i]);
        if (zox_valid(player) && !viewer_map_on(world, player, zox_id(MapViewerHeld)) &&
            zox_get_link(world, player, ViewerLink) == it->entities[i]) {
            viewer_point(world, player, 0);
        }
    }
}

static void view_hold_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        viewer_hold(world, get_input_action_player(world, it->entities[i]), 1);
    }
}

static void zox_events_viewers(ecs* world) {
    zox_on_add(viewer_pointed_event, [none] viewers.ViewerPicture, [none] interactions.TriggerSelect);
    zox_on_add(viewer_unpointed_event, [none] viewers.ViewerPicture, [none] interactions.Deselect);
    zox_on_add(view_hold_event, [none] viewers.ActionViewHold, [none] inputs.KeyDown);
}
