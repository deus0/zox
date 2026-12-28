// a camera's sky light from its realm's suns, for its view (rendering's RenderView); anyone else's too with a SkyTint,
//  how dark it is to them (senses/fun/sense.c)
//  - the realm linked directly, or through its streamer's terrain for existing game cameras, or the terrain it's on
//  - the suns' light summed, at least the night's; the direction is the brightest's
//  - a camera without a realm (menus, viewports) keeps its own: full daylight from above

void camera_sky_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(SkyTint);
    zox_sys_out(SunDirection);
    zox_sys_out(SunColor);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(SkyTint, tint);
        entity realm = zox_get_link(world, e, RealmLink);
        if (!zox_valid(realm)) {
            const entity streamed = zox_get_link(world, e, StreamLink);
            const entity terrain = zox_valid(streamed) ? streamed : zox_get_link(world, e, TerrainLink);
            realm = zox_valid(terrain) ? zox_get_link(world, terrain, RealmLink) : 0;
        }
        if (!zox_valid(realm) || !zox_has(realm, ClockTime)) {
            continue;
        }
        const double time = zox_getv(realm, ClockTime);
        float3 light = float3_zero;
        float brightest = -1;
        iter children = zox_children(world, realm);
        while (zox_children_next(children)) {
            for (int j = 0; j < children.count; j++) {
                const entity sun = children.entities[j];
                if (!zox_has(sun, Sun)) {
                    continue;
                }
                const float3 towards = sun_direction_at(sun_time_of_day(time, zox_getv(sun, DayLength), zox_getv(sun, DayStart)));
                const float3 color = sun_color_at(towards, zox_getv(sun, ColorRGB), zox_getv(sun, SecondaryColorRGB));
                const float3 sun_light = sun_light_at(towards, color);
                light = float3_add(light, sun_light);
                const float strength = sun_light.x + sun_light.y + sun_light.z;
                if (strength > brightest) {
                    brightest = strength;
                    if (SunDirection_ && SunColor_) {
                        SunDirection_[i].value = towards;
                        SunColor_[i].value = color;
                    }
                }
            }
        }
        if (brightest < 0) {
            continue;
        }
        tint->value = float3_max(sky_night_tint, light);
    }
    zox_sys_on_end();
} zoxd_system(camera_sky_system);
