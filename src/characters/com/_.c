zox_tag(Character);
zox_tag(CharacterUnique);
zoxc_float(CharacterSpeed);     // its speed stat, 1 a player's start: kept by stats (sys/speed.c), the move scales by it
zoxc_state(GenerateCharacter);
zox_tag(CharacterLink);      // links any entity to a character
#define zox_realm_characters_max 64
zox_tag(CharacterLinks);   // links to many character metas, i.e. from a realm
zox_tag(GenerateCharacters);  // a realm's character kinds to make: its work
zox_tag(CharacterSlime);   // a slime character meta
zox_tag(CharacterJelly);   // a jelly's, a soft bell that floats
zox_tag(Villager);         // a character meta living in towns, spawns most there (npcs/fun/population.c)
zox_tag(Guard);           // a villager kind keeping its town: armoured, armed (the game dresses it)
zox_tag(Elder);           // a villager kind that speaks for its town: one in each, by its square (npcs/sys/elder.c)
zox_tag(Merchant);        // a villager kind that keeps a shop, never rolled: one a shop, as rich as its rarity (doc/design/shops.md)
zox_tag(Monster);          // a character meta of the wild, none spawn in towns, villagers fight them (npcs/fun/population.c)
zox_tag(Critter);          // a character meta of animals (chickens, penguins), spawns the same anywhere
zox_tag(Sleeping);         // a character asleep, its regeneration faster and controls off
zox_tag(Ghost);            // a ghost's body, on its kind (doc/design/ghosts.md): no legs, see through, floating (npcs/fun/ghost.c)
// who a character is (its id window, stats/ui/ins/id.c), each links to its data (races, classes, jobs, clans modules),
//  none until they're made
zox_tag(RaceLink);
zox_tag(ClassLink);
zox_tag(JobLink);          // a job (jrpg style: what it does, apart from its class)
zox_tag(ClanLink);
zox_tag(TitleLink);

void zox_components_characters(ecs* world) {
    zoxd_tag(Character);
    zoxd_tag(CharacterUnique);
    zoxd_float(CharacterSpeed);
    zoxd_state(GenerateCharacter);
    zoxd_nf_link(CharacterLink);
    zoxd_nf_links(CharacterLinks);
    zoxd_tag_event(GenerateCharacters);
    zoxd_tag(CharacterSlime);
    zoxd_tag(CharacterJelly);
    zoxd_tag(Villager);
    zoxd_tag(Guard);
    zoxd_tag(Elder);
    zoxd_tag(Merchant);
    zoxd_tag(Monster);
    zoxd_tag(Critter);
    zoxd_tag(Sleeping);
    zoxd_tag(Ghost);
    zoxd_nf_link(RaceLink);
    zoxd_nf_link(ClassLink);
    zoxd_nf_link(JobLink);
    zoxd_nf_link(ClanLink);
    zoxd_nf_link(TitleLink);
}
