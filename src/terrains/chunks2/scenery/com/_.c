zox_tag(Scenery2);              // one that stands somewhere, its chunk's
zox_tag(SceneryKind2);          // its realm's: what can stand on its TilemapIndex
zoxc_byte(SceneryChance);       // of a hundred spots on its block, how many are its
zox_tag(SceneryPictureLink);    // a kind to its pictures, groups of a flow (textures/ins/group.c)
zox_tag(GenerateScenery2);      // a chunk whose tiles changed: its scenery is to stand again

static void zox_components_tile_scenery(ecs* world) {
    zoxd_tag(Scenery2);
    zoxd_tag(SceneryKind2);
    zoxd_byte(SceneryChance);
    zoxd_nf_links(SceneryPictureLink);
    zoxd_tag(GenerateScenery2);
}
