#include "prefabs.c"
#include "request.c"

static inline entity get_player_character(ecs *world, entity player) {
    return zox_get_link(world, player, CharacterLink);
}

entity get_linked_character(ecs* world, entity e) {
    return zox_get_link(world, e, CharacterLink);
}

// a character's kind in a word: a player, elder, merchant, villager, slime, monster or critter
const char* character_kind(ecs* world, entity e) {
    if (zox_valid(zox_get_link(world, e, PlayerLink))) {
        return "player";
    }
    return zox_has(e, Elder) ? "elder" : zox_has(e, Merchant) ? "merchant" : zox_has(e, Villager) ? "villager" :
        zox_has(e, CharacterSlime) ? "slime" : zox_has(e, Monster) ? "monster" : zox_has(e, Critter) ? "critter" : "character";
}
