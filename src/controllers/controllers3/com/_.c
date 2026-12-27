// zox_tag(Player3D)
zox_tag(Character3Player);
zoxc_float3(Movement3);

// what a player does with its actionbar and camera (inputs, Actions)
zox_tag(ActionStepNext);
zox_tag(ActionStepBack);
zox_tag(ActionPick);        // its stick: the place picked, from 0
zox_tag(ActionFreeCamera);
zox_tag(ActionZoom);        // its stick: y up closer
zox_tag(MapOrbitCamera);    // the input map of an orbit camera, on in its mode (eve/orbit.c)
zoxc_double(JumpPressed);   // on a player's jump action, when it was last pressed, till it's jumped (sys/jump.c)

// its settings, each its own tag (a setting's observer finds it by it, not its name)
zox_tag(SettingAutoJump);
zox_tag(SettingPhysicsTurn);

void zox_components_controllers3D(ecs *world) {
    zoxd_tag(ActionStepNext);
    zoxd_tag(ActionStepBack);
    zoxd_tag(ActionPick);
    zoxd_tag(ActionFreeCamera);
    zoxd_tag(ActionZoom);
    zoxd_tag(MapOrbitCamera);
    zoxd_double(JumpPressed);
    zoxd_tag(SettingAutoJump);
    zoxd_tag(SettingPhysicsTurn);

    // zoxd_tag(Player3D)
    zoxd_tag(Character3Player);
    zoxd_float3(Movement3);
}