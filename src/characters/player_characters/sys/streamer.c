// a player's character is another entity, its place comes by the link: a query on the character would write to the player instead
// a player who's their own streamer (fun/streamer.c) is where their character is; with none yet, or dead and gone, they stay
void player_streamer_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(Position3D, position);
        const entity character = zox_get_link(world, e, CharacterLink);
        if (zox_valid(character)) {
            position->value = zox_getv(character, Position3D);
        }
    }
    zox_sys_on_end();
} zoxd_system(player_streamer_system);
