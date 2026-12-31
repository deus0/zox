// the "See Through Portals" setting (Video): off, portals are only their colour and no view past one is drawn
//  and "Snap Portals" (Game): off, one shot opens right where it lands. A game sets its own default (portal_snap)
static void portals_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity setting = spawn_setting_byte(world, it->entities[i], "See Through Portals", portal_see_through);
        setting_tags(world, setting, zox_id(SettingTabVideo), zox_id(SettingSeeThroughPortals));
        const entity snap = spawn_setting_byte(world, it->entities[i], "Snap Portals", portal_snap);
        setting_tags(world, snap, zox_id(SettingTabGame), zox_id(SettingSnapPortals));
    }
}

static void portals_settings_on_dirty(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_has(e, SettingByte) && zox_has(e, SettingSeeThroughPortals)) {
            portal_see_through = zox_getv(e, SettingByte);
        } else if (zox_has(e, SettingByte) && zox_has(e, SettingSnapPortals)) {
            portal_snap = zox_getv(e, SettingByte);
        }
    }
}
