zox_tag(WorldBlock);
zox_tag(BlockSpawned);
zox_tag(BlockStandIn);         // a vox of a block's model drawn in its voxel's place: its cracks, or it fading in as placed
zox_tag(VodeFire);             // a burning block's flames, its vode's child (eve/fire.c)
zox_tag(UpdateVodesLod);       // a chunk with vodes at a new distance: their lods to set (sys/lods.c)
zox_tag(DespawnVodes);         // one whose vodes are out of range: to go (sys/despawn.c)
zox_tag(VodesUnique);          // a chunk with vodes one of a kind up close (sys/unique.c)
zox_tag(UpdateVodesUnique);    // one whose are to get their own models, or give them back
zox_tag(UniqueModelLink);      // a vode -> its own model, up close
zox_tag(UniqueModel);          // one
zox_tag(UniqueModelNew);       // one not meshed yet, so not shown

// smashable blocks (BlockSmash, fun/smash.c)
zoxc_float3(SmashHit);         // a damaged one's vode: where it was last hit, in the world
zoxc_byte(SmashChips);         // its gaps' last frame whose voxels flew off as chips
zox_tag(SmashBreak);           // its voxel went: its vode to fall apart (smash_break_system)
zox_tag(SmashPiece);           // a piece of one, falling
zox_tag(SmashFrom);            // a piece: the vode it broke off, there till it's drawn

// its settings, each its own tag (a setting's observer finds it by it, not its name)
zox_tag(SettingNoVodes);
zox_tag(SettingVoxCracks);
zox_tag(SettingUniqueBlocks);

void zox_components_vodes3(ecs* world) {
    zoxd_tag(SettingNoVodes);
    zoxd_tag(SettingVoxCracks);
    zoxd_tag(SettingUniqueBlocks);

    zoxd_tag(WorldBlock);
    zoxd_float3(SmashHit);
    zoxd_byte(SmashChips);
    zoxd_tag(SmashBreak);
    zoxd_tag(SmashPiece);
    zoxd_nf_link(SmashFrom);
    zoxd_nf_tag(BlockSpawned);
    zoxd_tag(BlockStandIn);
    zoxd_tag(VodeFire);
    zoxd_tag_event(UpdateVodesLod);
    zoxd_tag_event(DespawnVodes);
    zoxd_tag(VodesUnique);
    zoxd_tag_event(UpdateVodesUnique);
    zoxd_nf_link(UniqueModelLink);
    zoxd_tag(UniqueModel);
    zoxd_tag(UniqueModelNew);
}
