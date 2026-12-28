zox_tag(LootGroup);     // its children are loots, each given by its own SpawnChance in a hundred
zox_tag(LootOne);       // a group that gives one of its loots, never none, their SpawnChances its shares
zox_tag(LootLink);      // a group to roll: what gives loot its own (a dungeon, a chest, a character's kind, a block that
                        //  smashes), and a loot that gives a group's loot, not an item (ItemLink)
zox_tag(GenerateLoot);  // a realm's groups to make: its work

void zox_components_loot(ecs* world) {
    zoxd_tag(LootGroup);
    zoxd_tag(LootOne);
    zoxd_nf_link(LootLink);
    zoxd_tag_event(GenerateLoot);
}
