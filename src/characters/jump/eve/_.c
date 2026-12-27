#include "jump.c"
#include "land.c"

void zox_events_jump(ecs* world) {
    zox_on_add(jump_event, [none] jumps.TriggerJump);
    zox_on_add(jump_sound_event, [none] jumps.Jumped, [none] !jumps.SilentJumper);
    zox_on_add(land_sound_event, [none] jumps.Landed, [none] !jumps.SilentJumper);
    zox_on_add(land_rumble_event, [none] jumps.Landed, [none] players.PlayerCharacter);
    // whoever else reacts sees them too, their removal lands after (deferred)
    zox_on_add(jumped_cleanup_event, [none] jumps.Jumped);
    zox_on_add(landed_cleanup_event, [none] jumps.Landed);
}
