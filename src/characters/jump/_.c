// Jumping, swimming and footsteps, any character's, 3D or 2D
//  - TriggerJump asks for a jump (a player, an npc, a button, a script): jump_event answers it and takes it off
//  - Jump is its clock, there from its first jump: its body crouches, it's pushed off, it lands (sys/land.c)
//  - Jumped and Landed are its events, for whoever reacts
//  - whether it can: get_character_can_jump
zox_tag(TriggerJump);
zox_tag(Jumped);
zox_tag(Landed);
zoxc_double(Jump);           // seconds till it's pushed off (its crouch, then zox_jump_time), 0 in the air, below 0 since it landed
zox_tag(SilentJumper);
zox_tag(Footsteps);          // makes footstep sounds (sys/footsteps.c)
zoxc_float(FootstepDistance);  // ground walked since its last step
zoxc_byte(FlyMode);

#include "com/_.c"
#include "set/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"

// TODO: Falling - FallSounds, FallDamage! Count Height

void import_jumps(ecs* world) {
    zox_module(jumps);
    zoxd_nf_tag(TriggerJump);
    zoxd_nf_tag(Jumped);
    zoxd_nf_tag(Landed);
    zoxd_double(Jump);
    zox_components_jump_arc(world);
    zoxd_tag(SilentJumper);
    zoxd_tag(Footsteps);
    zoxd_float(FootstepDistance);
    zoxd_byte(FlyMode);
    zox_systems_jump(world);
    zox_events_jump(world);
}
