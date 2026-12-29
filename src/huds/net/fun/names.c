#define net_player_name_max 64

// a player here by its character's name, as the others' bodies for it are named (controllers/net)
void net_player_name(ecs* world, entity player, char* name) {
    const entity character = zox_get_link(world, player, CharacterLink);
    generate_name(zox_valid(character) && zox_has(character, Seed) ? (uint) zox_getv(character, Seed) : 0, name);
}

void net_peer_name(ecs* world, entity peer, char* name) {
    generate_name((uint) zox_getv(peer, Seed), name);
}

// the players on this machine beside one, a split screen's
uint net_players_beside(ecs* world, entity player, entity* beside, uint max) {
    const entity game = zox_get_parent(world, player);
    uint count = 0;
    if (!zox_valid(game)) {
        return 0;
    }
    zox_each_child(world, game, zox_id(Player), other) {
        if (other != player && count < max) {
            beside[count++] = other;
        }
    }
    return count;
}
