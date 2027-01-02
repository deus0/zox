#include "begin.c"
#include "navigation.c"
#include "click.c"
#include "gamepad_ui.c"

void zox_systems_navigation(ecs* world) {
    zox_observer(navigation_device_mode_changed, EcsOnSet, [none] inputs.DeviceModeDirty);
    zox_on_add(window_navigation_pending_event, [none] windows.Window);
    zox_system(
        navigation_pan_view_system,
        zoxp_update,
        [in] core.Target,
        [none] inputs.DeviceNavigator,
        [none] !core.Disabled,
        [none] ui.Navigator
    );
    // after zoxp_update's barrier: its Target is picked there, and the handle it steps and the text its SlideEvent writes are read there.
    //  A drag's SlideEvent is called on the workers too (slide_event_system)
    zox_system(
        navigation_slider_system,
        zoxp_contacts,
        [in] core.Target,
        [out] ui.SlideTimer,
        [none] inputs.DeviceNavigator,
        [none] !core.Disabled,
        [none] ui.Navigator
    );
    // after zoxp_update's barrier, its Target picked. It only says which tab: showing it may spawn windows
    zox_system(
        navigation_tabs_system,
        zoxp_contacts,
        [in] core.Target,
        [none] inputs.DeviceNavigator,
        [none] !core.Disabled,
        [none] ui.Navigator
    );
    zox_system(
        element_navigation_begin_system,
        zoxp_update,
        [out] core.Target,
        [none] inputs.DeviceNavigator,
        [none] !core.Disabled,
        [none] ui.Navigator,
    );
    // straight after the navigators looked: cleared at the frame's end, one added since they did was never seen (a
    //  dialogue's choices, mid frame)
    zox_system(navigation_pending_clear_system, zoxp_update, [none] ui.NavigationPending);
    zox_system(
        element_navigation_system,
        zoxp_update,
        [out] ui.NavigatorState,
        [out] ui.NavigatorTimer,
        [out] core.Target,
        [none] inputs.DeviceNavigator,
        [none] !core.Disabled,
        [none] ui.Navigator,
    );
    // NOTE: Has to be after raycasting system
    zox_system(
        device_click_system,
        zoxp_update,
        [in] core.Target,
        [out] interactions.ClickingEntity,
        [none] inputs.DeviceNavigator,
        [none] !core.Disabled,
        [none] ui.Navigator,
    );
}
