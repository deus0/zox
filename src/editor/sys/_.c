#include "hierarchy.c"
#include "files.c"
#include "inspector.c"
#include "music.c"
#include "inspector_label.c"
#include "max_system_time.c"
#include "fps.c"
#include "label.c"

void zox_systems_editor(ecs *world) {
    zox_system(
        fps_display_system,
        zoxp_update,
        [out] texts.TextData,
        [out] editor.FPSDisplayTicker,
        [none] texts.Text,
        [none] editor.FPSDisplay,
    );
    zox_system(
        debug_label_system,
        zoxp_update,
        [in] editor.DebugLabelData,
        [out] texts.TextData,
        [none] texts.Text,
        [none] editor.GameDebugLabel
    );
    zox_system(
        inspector_label_system,
        zoxp_update,
        [in] core.ComponentType,
        [in] core.Target,
        [in] core.ComponentTarget,
        [none] editor.InspectorLabel,
        [none] !core.Invisible,
    );
    zox_system(
        hierarchy_refresh_system,
        zoxp_update,
        [none] widgets.VirtualList
    );
    zox_system_1(
        music_editor_system,
        zoxp_spawn,
        [in] core.Target,
        [out] editor.MusicEditorView,
        [none] editor.MusicEditor,
        [none] !core.Invisible
    );
    // main thread: it spawns uis
    zox_system_1(
        fps_display_show_system,
        zoxp_spawn,
        [none] players.Player
    );
#ifdef zox_time_systems
    zox_system(
        max_system_time_label_system,
        zoxp_update,
        [out] texts.TextData,
        [none] texts.Text,
        [none] editor.MaxSystemTimeLabel
    );
#endif
}
