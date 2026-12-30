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
    // main thread: it reads GenerateCharacter's state by value on the one frame it is zox_dirty_end, its increment runs in zoxp_update before a worker reader would
    zox_system_1(
        character_restored_equips_system,
        zoxp_spawn,
        [in] characters.GenerateCharacter,
        [out] parts.BodyDirty,
        [none] saves.Loaded
    );
}
