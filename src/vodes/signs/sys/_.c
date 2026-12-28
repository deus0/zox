#include "window.c"

void zox_systems_signs(ecs* world) {
    // main thread, with the frame's other ones (doc/engine/systems.md): spawns its window
    zox_system_1(
        sign_use_system,
        zoxp_spawn,
        [in] signs.SignUseBlock,
        [none] signs.SignUse,
    );
    // main thread: pops its window out, the platform's keyboard
    zox_system_1(
        sign_window_system,
        zoxp_spawn,
        [in] signs.SignUseBlock,
        [none] signs.SignWindow,
    );
}
