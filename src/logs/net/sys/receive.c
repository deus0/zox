// what came to a room or a net player, said here (fun/say.c)
void chat_receive_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PacketQueue);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PacketQueue, queue);
        for (size_t j = 0; j < queue->count; j++) {
            if (queue->ptr[j].state == zox_packet_queue_process && queue->ptr[j].type == zox_packet_msg) {
                chat_receive(world, e, &queue->ptr[j]);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(chat_receive_system);
