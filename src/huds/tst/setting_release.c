// tst: setting_release, a slider's setting that makes work (SettingOnRelease) applied (Dirty) once, as it's let go,
//  with the last value; another's at each value as it slides
//  - bare settings and sliders, slid through three values by the options menu's slide (on_settings_slide)
//  - its slider gone with its menu, not let go: applied too; a gamepad's step (no drag): at once
//  - run: bash bsh/tst.sh setting_release
static int zox_tst_setting_applied;     // times the watched setting was
static byte zox_tst_setting_last;       // its value the last time
static entity zox_tst_setting_watched;

static void zox_tst_setting_applied_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (e == zox_tst_setting_watched) {
            zox_tst_setting_applied++;
            zox_tst_setting_last = zox_getv(e, SettingByte);
        }
    }
}

static entity zox_tst_setting_slid(ecs* world, entity slider, byte dragged) {
    const entity handle = zox_new();
    zox_set_parent(world, handle, slider);
    zox_setv(handle, SlideEvent, &on_settings_slide);
    zox_setv(handle, DraggableState, dragged);
    for (byte value = 2; value <= 4; value++) {
        on_settings_slide(world, &(SlideEventData) { .dragged = handle, .value = value });
    }
    return handle;
}

static void zox_tst_setting_release_check(ecs* world) {
    zox_on_add(zox_tst_setting_applied_event, [none] settings.Setting, [none] core.Dirty);
    for (byte waits = 0; waits < 2; waits++) for (byte way = 0; way < 3; way++) {
        const entity app = zox_new(), slider = zox_new(), text = zox_new();
        const entity setting = spawn_setting_byte_slider(world, app, "Slid", 1, (byte2) { 1, 6 });
        if (waits) {
            zox_add(setting, SettingOnRelease);
        }
        zox_link(world, slider, SettingLink, setting);
        zox_add(text, Text);
        zox_setv(text, TextData, 0);
        zox_set_parent(world, text, slider);
        zox_tst_setting_watched = setting;
        zox_tst_setting_applied = 0;
        const entity handle = zox_tst_setting_slid(world, slider, way < 2);
        const int slid = way == 2 || !waits ? 3 : 0;
        zox_tst_check(zox_tst_setting_applied == slid, "waits [%i] way [%i]: applied [%i] times while slid, not [%i]", waits, way,
            zox_tst_setting_applied, slid);
        if (way) {
            zox_delete(slider);     // its menu closed
        } else {
            zox_setv(handle, DraggableState, 0);
            zox_add(handle, Dirty);
        }
        zox_run(world, zox_id(unlink_system));
        const int all = slid ? slid : 1;
        zox_tst_check(zox_tst_setting_applied == all && zox_tst_setting_last == 4,
            "waits [%i] way [%i]: applied [%i] times in all, not [%i], the last with [%i]", waits, way, zox_tst_setting_applied, all,
            zox_tst_setting_last);
        zox_delete(app);
        if (!way) {
            zox_delete(slider);
        }
    }
    zox_tst_setting_watched = 0;
}
