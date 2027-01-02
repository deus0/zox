// a camera's sky light from its realm's suns, for its view (rendering's RenderView); anyone else's too with a SkyTint,
//  how dark it is to them (senses/fun/sense.c)
//  - the realm linked directly, or through its streamer's terrain for existing game cameras, or the terrain it's on
//  - the suns' light summed, at least the night's; the direction is from its terrain to the brightest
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
        const entity streamed = zox_get_link(world, e, StreamLink);
        const entity terrain = zox_valid(streamed) ? streamed : zox_get_link(world, e, TerrainLink);
        entity realm = zox_get_link(world, e, RealmLink);
        if (!zox_valid(realm)) {
            realm = zox_valid(terrain) ? zox_get_link(world, terrain, RealmLink) : 0;
        }
        float3 light, towards, color;
        if (!realm_sky_light(world, realm, terrain, &light, &towards, &color)) {
            continue;
        }
        tint->value = light;
        if (SunDirection_ && SunColor_) {
            SunDirection_[i].value = towards;
            SunColor_[i].value = color;
        }
    }
    zox_sys_on_end();
} zoxd_system(camera_sky_system);
