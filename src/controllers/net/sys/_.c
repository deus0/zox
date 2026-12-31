#include "land.c"
#include "share.c"

void define_systems_controllersnet(ecs* world) {
    zox_system(
        net_peer_land_system,
        zoxp_update,
        [in] networking.NetTick,
        [in] transforms3.Position3D,
        [none] networking.NetPeer
    );
    zox_system(
        net_share_open_system,
        zoxp_update,
        [none] networking.NetJournal
    );
    zox_system(
        net_realm_elsewhere_system,
        zoxp_update,
        [none] networking.NetPlayer,
        [none] networking.NetJoined
    );
    zox_system(
        net_on_ground_system,
        zoxp_update,
        [in] physics.Grounded,
        [out] networking.NetOnGround
    );
}

// what a player's room or net player streams: its character, as it changes (spawned, respawned)
void net_character_link_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity link = zox_get_link(world, e, NetLink);
        if (!zox_valid(link)) {
            continue;
        }
        const entity character = zox_get_link(world, e, CharacterLink);
        if (zox_get_link(world, link, NetTransformLink) != character) {
            zox_set_link(world, link, NetTransformLink, zox_valid(character) ? character : 0);
        }
        if (zox_valid(character) && !zox_has(character, NetOnGround)) {
            zox_add(character, NetOnGround);
        }
        // joined and not spawned yet: it spawns at the host's character (once it's heard of it)
        if (!zox_has(link, NetJoined) || zox_valid(character)) {
            continue;
        }
        entity peers[zox_net_peers_max];
        const uint count = net_peers(world, link, peers, zox_net_peers_max);
        const entity host = net_peer_by_id(world, peers, count, zox_net_host_peer);
        if (zox_valid(host)) {
            zox_setv(e, SpawnPosition, zox_getv(host, NetPosition));
        }
    }
    zox_sys_on_end();
} zoxd_system(net_character_link_system);

void zox_systems_controllers_net(ecs *world) {
    zox_system(
        net_character_link_system,
        zoxp_update,
        [none] players.Player
    );
    // main thread: it spawns characters
    zox_system_1(
        net_body_spawn_system,
        zoxp_spawn,
        [in] core.Seed,
        [in] networking.NetPosition,
        [in] networking.NetRotation,
        [none] networking.NetPeer
    );
    zox_system(
        net_body_follow_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [out] physics3.Velocity3D,
        [out] transforms3.Rotation3D,
        [out] physics.Grounded,
        [none] controllersnet.NetBody
    );
    // main thread: it spawns gear items
    zox_system_1(
        net_body_equips_system,
        zoxp_spawn,
        [in] characters.GenerateCharacter,
        [out] parts.BodyDirty,
        [none] controllersnet.NetBody
    );
}
