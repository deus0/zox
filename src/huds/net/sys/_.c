#include "players.c"

void zox_systems_huds_net(ecs* world) {
    zox_system(
        net_room_rows_system,
        zoxp_update,
        [out] texts.TextData,
        [none] hudsnet.NetRoomRow
    );
    zox_system_1(
        net_players_system,
        zoxp_spawn,
        [in] inputs.ZeviceButton,
        [none] hudsnet.ActionPlayers
    );
}
