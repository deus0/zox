// a 2D character is owner's pal from now on, stopping this far from who it goes for; returns its npc2
entity spawn_pal2(ecs* world, entity character, entity owner, float buffer) {
    const entity e = spawn_npc2(world, character, buffer);
    zox_remove(e, Npc2Hunts);
    zox_add(e, Pal2);
    zox_link(world, character, AllyLink, owner);
    return e;
}

// an item (prefab_item_active's) that keeps pals out, another a while after one's lost
void pal2_item(ecs* world, entity item, float every, float tether) {
    zox_add(item, ItemPal2);
    summon2_skill(world, item, 1, tether);
    skill_set_cast(world, item, 0, every);
    zox_setv(item, ExperienceValue, 0);
}
