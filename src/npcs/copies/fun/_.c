#include "kinds.c"
#include "ready.c"

// definitions here and elsewhere that go to the other machines, or never do
void zox_components_npccopies(ecs* world) {
    const entity often[] = { zox_id(Position3D), zox_id(Rotation3D) };
    for (byte i = 0; i < 2; i++) {
        zox_add_id(often[i], zox_id(Shared));
        zox_add_id(often[i], zox_id(SharedOften));
    }
    zox_add(zox_id(NpcMade), Shared);
    zox_add(zox_id(Dead), Shared);
    zox_add(zox_id(Npc), OwnerOnly);
    zox_add(zox_id(Jumper), OwnerOnly);
}
