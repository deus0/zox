entity spawn_gamepad_sdl_controller(
    ecs* world,
    entity parent,
    zox_sdl_gamepad* controller)
{
    // TODO: Refactor our devices to by children of App
    //      - Device switching should then attach to player when equiped!
    const char* name = zox_sdl_gamepad_name(controller);
    entity e = spawn_gamepad_new(
        world,
        parent);
    zox_name(name);
    // TODO: Remove this until its enabled and active
    // zox_set_parent(world, e, player);
    zox_setv(e, SdlGameController, controller);
    zox_log("New Gamepad [%s] added to [%s]",
        name,
        zox_getn(parent));
    // zox_set_parent(world, e, parent);
    return e;
}
