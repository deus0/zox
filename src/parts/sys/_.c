#include "character.c"
#include "combine.c"
#include "wear_average.c"
#include "bones.c"
#include "equip.c"
#include "refine.c"

void zox_systems_parts(ecs* world) {
    zox_system_1(parts_window_refresh, zoxp_spawn, [none] parts.PartsDirty);
    zox_system(
        body_again_system,
        zoxp_update,
        [out] parts.BodyAgain,
        [out] parts.BodyDirty,
        [none] bones.SkeletonOwner,
    );
    zox_system(
        body_combine_system,
        zoxp_update,
        [out] parts.BodyDirty,
        [out] parts.BodySize,
        [out] blocks.BlockScale,
        [none] bones.SkeletonOwner,
    );
    zox_system(
        wear_average_system,
        zoxp_update,
        [none] models.WearAverage,
        [none] ?Prefab,
    );
    zox_system_1(
        character_body_spawn_system,
        zoxp_spawn,
        [in] characters.GenerateCharacter,
        [out] parts.BodyDirty,
        [none] bones.SkeletonOwner,
    );
    zox_system_1(
        character_bone_spawn_system,
        zoxp_spawn,
        [in] parts.BodySize,
        [in] blocks.BlockScale,
        [out] parts.BodyDirty,
        [none] bones.SkeletonOwner,
    );
    zox_system_1(
        character_player_equips_system,
        zoxp_spawn,
        [in] characters.GenerateCharacter,
        [out] parts.BodyDirty,
        [none] players.PlayerCharacter,
        [none] !saves.Loaded     // a character its journal restored has its starting gifts
    );
    // after zoxp_update's barrier: GenerateCharacter steps there, on the one frame it's zox_dirty_end, and body_combine_system
    //  steps BodyDirty. The body's slots were spawned in that frame's zoxp_spawn
    zox_system(
        character_restored_equips_system,
        zoxp_contacts,
        [in] characters.GenerateCharacter,
        [out] parts.BodyDirty,
        [none] saves.Loaded
    );
}
