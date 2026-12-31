// Jumping, swimming and footsteps, any character's, 3D or 2D
//  - TriggerJump asks for a jump (a player, an npc, a button, a script): jump_event answers it and takes it off
//  - Jump is its clock, there from its first jump: its body crouches, it's pushed off, it lands (sys/land.c)
//  - Jumped and Landed are its events, for whoever reacts
//  - whether it can: get_character_can_jump

#include "com/_.c"
#include "set/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"

// TODO: Falling - FallSounds, FallDamage! Count Height

void import_jumps(ecs* world) {
    zox_module(jumps);
    zox_components_jump(world);
    zox_systems_jump(world);
    zox_events_jump(world);
}
