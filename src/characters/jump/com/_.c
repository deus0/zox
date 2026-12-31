zox_tag(JumpLetGo);          // its button's let go of since it jumped (sys/weight.c)
zoxc_float(AirTime);         // seconds it's been off the ground, on one that can jump late (zox_jump_late)

void zox_components_jump_arc(ecs* world) {
    zoxd_nf_tag(JumpLetGo);
    zoxd_float(AirTime);
}
