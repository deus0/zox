// a room's peer is where its player is: what's near it is told to it (fun/near.c), and land is there for it (controllers/net)
void share_place_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_in(NetPosition);
    zox_sys_out(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(NetPosition, heard);
        zox_sys_o(Position3D, position);
        position->value = heard->value;
    }
    zox_sys_on_end();
} zoxd_system(share_place_system);
