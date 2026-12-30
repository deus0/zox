// in a room time goes on (KeepsTime), the app's with its window minimised and the realm's with its game paused: it runs what others
//  see, a host its world and one who joined what's near it (sharing/fun/near.c)
//  - by what's there, a room or a net player welcomed into one, so however a room ends its time is its own again
void net_keeps_time_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    byte in_room = 0;
    zox_each_begin(NetRoom);
        in_room |= zox_valid(e);
    zox_each_end();
    zox_each_begin(NetJoined);
        in_room |= zox_valid(e);
    zox_each_end();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (in_room != zox_has(e, KeepsTime)) {
            zox_set_tag(e, KeepsTime, in_room);
        }
    }
    zox_sys_on_end();
} zoxd_system(net_keeps_time_system);
