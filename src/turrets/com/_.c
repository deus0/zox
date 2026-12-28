// a kind of turret, on its block: its range (RadiusFloat, blocks), its joints' motor, its head's model, its attack
zox_tag(BlockTurret);
zoxc_float2(TurretMotor);   // a joint's: its top speed (radians a second) and how fast it gets there (a second)
zox_tag(TurretHeadLink);    // the model of its head, its barrel +y, its top +z, its pitch about its middle
zox_tag(TurretSkillLink);   // the skill it attacks with (a shoot), its placed ones' an instance of it
// a placed one, on its block vox: Target its foe, TargetPosition where it aims, RadiusFloat its range in the world
zox_tag(Turret);
zox_tag(TurretSearching);   // it looks for the closest foe, for a frame (sys/sight.c)
// its parts, each Jointed (JointAxis, JointLimits) to what it's under
zox_tag(TurretPart);
zox_tag(TurretHead);        // the one that pitches

void zox_components_turrets(ecs* world) {
    zoxd_tag(BlockTurret);
    zoxd_float2(TurretMotor);
    zoxd_nf_link(TurretHeadLink);
    zoxd_nf_link(TurretSkillLink);
    zoxd_tag(Turret);
    zoxd_tag(TurretSearching);
    zoxd_tag(TurretPart);
    zoxd_tag(TurretHead);
}
