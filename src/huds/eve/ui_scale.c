// the UI Scale changed, picked or by its window (ui/sys/settings.c, before this): what's made once and stays follows it, the
//  mouse, its held item and each player's tooltip
void ui_scale_huds_event(iter* it) {
    (void) it;
    ecs* world = it->world;
    const entity mouse = zox_valid(local_mouse) ? zox_get_link(world, local_mouse, TextureLink) : 0;
    if (zox_valid(mouse)) {
        mouse_ui_scale(world, mouse);
    }
    for (int i = 0; i < players_playing; i++) {
        const entity player = zox_players[i], held = get_player_data_mouse(world, player);
        player_ui_scale_begin(world, player);
        zox_each_link(world, player, CanvasLink, canvas) {
            const entity tooltip = zox_get_child_by_id(world, canvas, zox_id(Tooltip));
            if (zox_valid(tooltip)) {
                tooltip_scale(world, tooltip);
            }
        }
        if (zox_valid(held)) {
            held_ui_scale(world, held);
        }
        player_ui_scale_end(world, player);
    }
}
