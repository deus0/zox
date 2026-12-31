zox_tag(TriggerJump);
zox_tag(Jumped);
zox_tag(Landed);
zoxc_double(Jump);           // seconds till it's pushed off (its crouch, then zox_jump_time), 0 in the air, below 0 since it landed
zox_tag(SilentJumper);
zox_tag(Footsteps);          // makes footstep sounds (sys/footsteps.c)
zoxc_float(FootstepDistance);  // ground walked since its last step
zoxc_byte(FlyMode);
zox_tag(JumpLetGo);          // its button's let go of since it jumped (sys/weight.c)
zoxc_float(AirTime);         // seconds it's been off the ground, on one that can jump late (zox_jump_late)

void zox_components_jump(ecs* world) {
    zoxd_nf_tag(TriggerJump);
    zoxd_nf_tag(Jumped);
    zoxd_nf_tag(Landed);
    zoxd_double(Jump);
    zoxd_tag(SilentJumper);
    zoxd_tag(Footsteps);
    zoxd_float(FootstepDistance);
    zoxd_byte(FlyMode);
    zoxd_nf_tag(JumpLetGo);
    zoxd_float(AirTime);
}
