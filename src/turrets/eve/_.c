#include "spawned.c"
#include "placer.c"

void zox_events_turrets(ecs* world) {
    zox_on_add(turret_on_spawned, [in] blocks.VoxelLocalPosition, [none] vodes3.BlockSpawned,
        (blocks.BlockLink, *), (chunks3.ChunkLink, *));
    zox_on_add(turret_on_character, [none] players.Player, [none] (characters.CharacterLink, *));
}
