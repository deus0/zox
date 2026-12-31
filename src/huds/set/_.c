// more ui
byte game_ui_has_taskbar = 0;// sizes
byte zox_autostart = 0;      // --autostart: skips the menus, and enters a new realm
byte zox_autostart_continue = 0;     // --continue: skips the menus, continues the newest save (a new realm if none)

#include "crosshair.c"
#include "pause.c"
// where the main menu is on its canvas, a game's own over a scene of its own
byte main_menu_alignment = zox_alignment_centre;
float2 main_menu_anchor = { 0.5f, 0.7f };
