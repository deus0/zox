#include "receive.c"
#include "open.c"
#include "close.c"

void zox_systems_logsnet(ecs* world) {
    zox_system_1(
        chat_receive_system,
        zoxp_spawn,
        [in] networking.PacketQueue,
        [out] networking.ReliableQueue,
        [out] networking.NetSequence
    );
    zox_system_1(
        chat_open_system,
        zoxp_spawn,
        [in] inputs.ZeviceButton,
        [none] logsnet.ActionChat
    );
    zox_system(
        chat_close_system,
        zoxp_update,
        [none] logsnet.ChatField
    );
}
